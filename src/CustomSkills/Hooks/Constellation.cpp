#include "Constellation.h"

#include "CustomSkills/CustomSkillsManager.h"
#include "RE/Offset.h"
#include "Sites.h"
#include "Detour.h"
#include "RE/StatsMenuLayout.h"
#include "CustomSkills/Ring.h"

#include <xbyak/xbyak.h>

namespace CustomSkills
{
	void Constellation::WriteHooks()
	{
		LoadSkydomePatch1();
		GetPointPatch();
		EnterConstellationPatch1();
		EnterConstellationPatch2();
		ExitConstellationPatch1();
		ExitConstellationPatch2();
		KinectPatch();
		UpdateConstellationPatch();
	}

	namespace
	{
		// mov ecx, [a_base + selectedTree]; call a_func; jmp a_retn
		struct CallWithSelectedTree : Xbyak::CodeGenerator
		{
			CallWithSelectedTree(const Xbyak::Reg64& a_base, std::uintptr_t a_func, std::uintptr_t a_retn)
			{
				Xbyak::Label funcLbl;
				Xbyak::Label retnLbl;

				mov(ecx, dword[a_base + RE::StatsMenuLayout::kSelectedTree]);
				call(ptr[rip + funcLbl]);
				jmp(ptr[rip + retnLbl]);

				L(funcLbl);
				dq(a_func);
				L(retnLbl);
				dq(a_retn);
			}
		};
	}

	void Constellation::LoadSkydomePatch1()
	{
		// mov [rdi+rbx*8+98h], rcx ... call [rax+188h]: same 0x28 bytes on SE and AE
		const auto hook = Sites::Address(Sites::ConstLoadSkydome);
		constexpr std::size_t len = 0x28;

		auto SetCImageShader = +[](RE::BSShaderProperty* shader, std::uint32_t index)
		{
			auto& controller = CustomSkillsManager::_cImageControllers[index];
			controller.SetShader(shader);
		};

		struct Patch : Xbyak::CodeGenerator
		{
			Patch(std::uintptr_t a_funcAddr, std::uintptr_t a_retn)
			{
				Xbyak::Label funcLbl;
				Xbyak::Label retnLbl;

				mov(edx, esi);
				call(ptr[rip + funcLbl]);
				jmp(ptr[rip + retnLbl]);

				L(funcLbl);
				dq(a_funcAddr);
				L(retnLbl);
				dq(a_retn);
			}
		};

		Patch patch{ reinterpret_cast<std::uintptr_t>(SetCImageShader), hook + len };
		util::WriteDetour(hook, len, patch);
	}

	void Constellation::GetPointPatch()
	{
		// Whole function replaced: StatsMenu "Point%02i" camera node lookup (SE 51668 / AE 52541).
		// Same layout on SE and AE: skydome root at menu+0x80, GetObjectByName, AsNode.
		// The vanilla skydome has Point00..Point17 only; the ring needs one point per tree,
		// otherwise zooming into tree 18+ dereferences a null node.
		const auto hook = Sites::Address(Sites::ConstGetPoint);

		auto GetPoint = +[](RE::StatsMenu* a_menu, std::int32_t a_index) -> RE::NiNode*
		{
			const auto root = *reinterpret_cast<RE::NiAVObject**>(reinterpret_cast<std::uintptr_t>(a_menu) + 0x80);
			if (!root) {
				return nullptr;
			}
			if (CustomSkillsManager::IsOurMenuMode() && CustomSkillsManager::_menuSkills->IsRing) {
				const auto& page = CustomSkillsManager::_menuSkills;
				if (!page->OwnSkydome) {
					const bool custom = std::ranges::any_of(page->Skills, [](const auto& sk) { return sk != nullptr; });
					Ring::LayoutSkydome(root, CustomSkillsManager::GetCurrentSkillCount(), custom);
				}
				CustomSkillsManager::OnSkillMenuSetup(a_menu);
			}
			char name[32];
			std::snprintf(name, sizeof(name), "Point%02i", a_index);
			const auto obj = root->GetObjectByName(RE::BSFixedString(name));
			if (obj) {
				return obj->AsNode();
			}
			return Ring::ExtraPoint(a_index);
		};

		auto& trampoline = SKSE::GetTrampoline();
		trampoline.write_branch<5>(hook, GetPoint);
	}

	void Constellation::EnterConstellationPatch1()
	{
		// SE stores the state from ebp (7 bytes), AE as an immediate (11 bytes)
		const auto hook = Sites::Address(Sites::ConstEnter1);
		const std::size_t len = Sites::Pick<std::size_t>(0x14, 0x18);

		auto EnterTree = +[](std::uint32_t a_index)
		{
			auto& controller = CustomSkillsManager::_cImageControllers[a_index];
			controller.Enter();
			CustomSkillsManager::SetPageLabelVisible(true);
		};

		CallWithSelectedTree patch{ Xbyak::util::rdi, reinterpret_cast<std::uintptr_t>(EnterTree), hook + len };
		util::WriteDetour(hook, len, patch);
	}

	void Constellation::EnterConstellationPatch2()
	{
		const auto hook = Sites::Address(Sites::ConstEnter2);
		constexpr std::size_t len = 0x22;

		auto EnterTree = +[](std::uint32_t a_index)
		{
			auto& controller = CustomSkillsManager::_cImageControllers[a_index];
			controller.Enter();
			CustomSkillsManager::SetPageLabelVisible(true);
		};

		CallWithSelectedTree patch{ Xbyak::util::rbx, reinterpret_cast<std::uintptr_t>(EnterTree), hook + len };
		util::WriteDetour(hook, len, patch);
	}

	void Constellation::ExitConstellationPatch1()
	{
		// up to the jump that follows "mov [rdi+rbx*8+0A0h], 2"
		const auto hook = Sites::Address(Sites::ConstExit1);
		const std::size_t len = Sites::Pick<std::size_t>(0x62, 0x5C);

		auto ExitTree = +[](std::uint32_t a_index)
		{
			auto& controller = CustomSkillsManager::_cImageControllers[a_index];
			if (controller.shader && !*CustomSkillsManager::IsSingleSkillMode) {
				controller.Exit();
			}
			CustomSkillsManager::SetPageLabelVisible(false);
		};

		CallWithSelectedTree patch{ Xbyak::util::rdi, reinterpret_cast<std::uintptr_t>(ExitTree), hook + len };
		util::WriteDetour(hook, len, patch);
	}

	void Constellation::ExitConstellationPatch2()
	{
		const auto hook = Sites::Address(Sites::ConstExit2);
		const std::size_t len = Sites::Pick<std::size_t>(0x4D, 0x4A);

		auto ExitTree = +[](std::uint32_t a_index)
		{
			auto& controller = CustomSkillsManager::_cImageControllers[a_index];
			if (controller.shader) {
				controller.Exit();
			}
			CustomSkillsManager::SetPageLabelVisible(false);
		};

		CallWithSelectedTree patch{ Xbyak::util::rdi, reinterpret_cast<std::uintptr_t>(ExitTree), hook + len };
		util::WriteDetour(hook, len, patch);
	}

	void Constellation::KinectPatch()
	{
		// the new tree index is in esi on SE and in r13d on AE
		const auto hook = Sites::Address(Sites::ConstKinect);
		const std::size_t len = Sites::Pick<std::size_t>(0x69, 0x6B);

		auto SetSelectedTree = +[](RE::StatsMenu* a_statsMenu, std::uint32_t a_newIndex)
		{
			auto& data = compat::StatsData(a_statsMenu);
			const std::uint32_t oldIndex = data.selectedTree;
			auto& controllers = CustomSkillsManager::_cImageControllers;

			controllers[oldIndex].Exit();

			data.selectedTree = a_newIndex;
			controllers[a_newIndex].Enter();
		};

		struct Patch : Xbyak::CodeGenerator
		{
			Patch(std::uintptr_t a_funcAddr, std::uintptr_t a_retn)
			{
				Xbyak::Label funcLbl;
				Xbyak::Label retnLbl;

				mov(rcx, rdi);
				if (REL::Module::IsAE()) {
					mov(edx, r13d);
				}
				else {
					mov(edx, esi);
				}
				call(ptr[rip + funcLbl]);
				jmp(ptr[rip + retnLbl]);

				L(funcLbl);
				dq(a_funcAddr);
				L(retnLbl);
				dq(a_retn);
			}
		};

		Patch patch{ reinterpret_cast<std::uintptr_t>(SetSelectedTree), hook + len };
		util::WriteDetour(hook, len, patch);
	}

	void Constellation::UpdateConstellationPatch()
	{
		// loop body up to "inc edi"
		const auto hook = Sites::Address(Sites::ConstUpdate);
		const std::size_t len = Sites::Pick<std::size_t>(0xAF, 0xB2);

		auto UpdateConstellation = +[](std::uint32_t a_index)
		{
			CustomSkillsManager::_cImageControllers[a_index].Update();
		};

		struct Patch : Xbyak::CodeGenerator
		{
			Patch(std::uintptr_t a_funcAddr, std::uintptr_t a_retnAddr)
			{
				Xbyak::Label funcLbl;
				Xbyak::Label retnLbl;

				mov(ecx, edi);
				call(ptr[rip + funcLbl]);
				jmp(ptr[rip + retnLbl]);

				L(funcLbl);
				dq(a_funcAddr);

				L(retnLbl);
				dq(a_retnAddr);
			}
		};

		Patch patch{ reinterpret_cast<std::uintptr_t>(UpdateConstellation), hook + len };
		util::WriteDetour(hook, len, patch);
	}
}
