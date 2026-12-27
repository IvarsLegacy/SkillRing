#include "SkillUse.h"

#include "CustomSkills/CustomSkillsManager.h"
#include "RE/Offset.h"
#include "Sites.h"

#include <xbyak/xbyak.h>

#pragma section(".jit", execute)

namespace CustomSkills
{
	void SkillUse::WriteHooks()
	{
		UseSkillPatch();
		ConstructibleObjectBottomBarPatch();
		ConstructibleObjectCreationPatch();
	}

	void SkillUse::UseSkillPatch()
	{
		auto vtbl = REL::Relocation<std::uintptr_t>(RE::VTABLE_PlayerCharacter[0]);

		_UseSkill = vtbl.write_vfunc(247, &SkillUse::UseSkill);
	}

	[[nodiscard]] static std::shared_ptr<Skill> GetWorkbenchSkill(
		const RE::TESFurniture* a_furniture)
	{
		for (const RE::BGSKeyword* const keyword :
			 std::span(a_furniture->keywords, a_furniture->numKeywords)) {

			if (!keyword)
				continue;

			const auto str = std::string_view(keyword->formEditorID);
			static constexpr auto prefix = "CustomSkillWorkbench_"sv;
			if (str.size() <= prefix.size() ||
				::_strnicmp(str.data(), prefix.data(), prefix.size()) != 0) {
				continue;
			}

			if (const auto skill = CustomSkillsManager::FindSkill(str.substr(prefix.size()))) {
				return skill;
			}
		}

		return nullptr;
	}

	[[nodiscard]] static std::shared_ptr<Skill> GetObjectSkill(const RE::TESForm* a_object)
	{
		const auto keywordForm = skyrim_cast<const RE::BGSKeywordForm*>(a_object);
		if (!keywordForm)
			return nullptr;

		for (const RE::BGSKeyword* const keyword :
			 std::span(keywordForm->keywords, keywordForm->numKeywords)) {

			if (!keyword)
				continue;

			const auto str = std::string_view(keyword->formEditorID);
			static constexpr auto prefix = "CustomSkillAdvance_"sv;
			if (str.size() <= prefix.size() ||
				::_strnicmp(str.data(), prefix.data(), prefix.size()) != 0) {
				continue;
			}

			if (const auto skill = CustomSkillsManager::FindSkill(str.substr(prefix.size()))) {
				return skill;
			}
		}

		return nullptr;
	}

	static bool UpdateSelectedItemDisplay(RE::CraftingSubMenus::ConstructibleObjectMenu* a_menu)
	{
		const auto skill = GetWorkbenchSkill(a_menu->furniture);
		if (!skill)
			return false;

		std::array<RE::GFxValue, 3> craftingInfo;
		craftingInfo[0].SetString(skill->GetName());
		craftingInfo[1].SetNumber(skill->GetLevel());
		craftingInfo[2].SetNumber(skill->GetProgressPercent());

		a_menu->bottomBarInfo.Invoke("UpdateCraftingInfo", craftingInfo);

		return true;
	}

	void SkillUse::ConstructibleObjectBottomBarPatch()
	{
		auto hook = REL::Relocation<std::uintptr_t>(Sites::Address(Sites::SkillUseBottomBar));

		__declspec(allocate(".jit")) alignas(
			16) static constinit auto buffer = util::jit_buffer<80>();

		// AE: cmp cl, 11h / ja else  -- menu in rdi
		//     skill branch: mov rcx, rdi; call; jmp end   (hook+5 .. end = hook+0Dh, else = hook+12h)
		// SE: cmp eax, 11h / ja else -- menu in rsi, rcx already = rsi
		//     skill branch: call; jmp end                 (hook+5, end = hook+12h, else = hook+0Ch)
		// menu: AE r15, SE rbp; end of the vanilla skill-use block: AE hook+23h, SE hook+1Fh
		struct Patch : Xbyak::CodeGenerator
		{
			Patch(std::uintptr_t a_hookAddr, std::uintptr_t a_funcAddr)
				: Xbyak::CodeGenerator(buffer.size(), buffer.data())
			{
				Xbyak::Label customSkill;
				Xbyak::Label funcLbl;

				const bool ae = REL::Module::IsAE();
				const auto& menu = ae ? Xbyak::util::r15 : Xbyak::util::rbp;

				cmp(eax, 0x11);
				ja(customSkill);
				jmp(ptr[rip]);
				dq(a_hookAddr + 0x5);

				L(customSkill);
				mov(rcx, ptr[menu + offsetof(RE::CraftingSubMenus::ConstructibleObjectMenu, furniture)]);
				movaps(xmm1, xmm0);
				call(ptr[rip + funcLbl]);

				jmp(ptr[rip]);
				dq(a_hookAddr + (ae ? 0x23 : 0x1F));

				L(funcLbl);
				dq(a_funcAddr);
			}
		};

		if (auto ctx = util::write_context(buffer.data(), buffer.size())) {
			auto patch = Patch(
				hook.address(),
				reinterpret_cast<std::uintptr_t>(&UpdateSelectedItemDisplay));
			patch.ready();
			assert(((patch.getSize() + 0xF) & ~0xF) == buffer.size());
		}

		// TRAMPOLINE: 14
		auto& trampoline = SKSE::GetTrampoline();
		trampoline.write_branch<5>(hook.address(), buffer.data());
	}

	static void UseWorkbench(const RE::TESFurniture* a_furniture, float a_amount)
	{
		if (const auto skill = GetWorkbenchSkill(a_furniture)) {
			skill->Advance(a_amount);
		}
	}

	void SkillUse::ConstructibleObjectCreationPatch()
	{
		auto hook = REL::Relocation<std::uintptr_t>(Sites::Address(Sites::SkillUseCraft));

		__declspec(allocate(".jit")) alignas(16) static auto buffer = util::jit_buffer<64>();

		struct Patch : Xbyak::CodeGenerator
		{
			Patch(std::uintptr_t a_hookAddr, std::uintptr_t a_funcAddr)
				: Xbyak::CodeGenerator(buffer.size(), buffer.data())
			{
				Xbyak::Label customSkill;
				Xbyak::Label funcLbl;

				cmp(eax, 0x11);
				ja(customSkill);
				jmp(ptr[rip]);
				dq(a_hookAddr + 0x5);

				L(customSkill);
				mov(rcx,
					ptr[r15 + offsetof(RE::CraftingSubMenus::ConstructibleObjectMenu, furniture)]);
				movaps(xmm1, xmm0);
				call(ptr[rip + funcLbl]);

				jmp(ptr[rip]);
				dq(a_hookAddr + 0x23);

				L(funcLbl);
				dq(a_funcAddr);
			}
		};

		if (auto ctx = util::write_context(buffer.data(), buffer.size())) {
			auto patch = Patch(hook.address(), reinterpret_cast<std::uintptr_t>(&UseWorkbench));
			patch.ready();
			assert(((patch.getSize() + 0xF) & ~0xF) == buffer.size());
		}

		// TRAMPOLINE: 14
		auto& trampoline = SKSE::GetTrampoline();
		trampoline.write_branch<5>(hook.address(), buffer.data());
	}

	void SkillUse::UseSkill(
		RE::PlayerCharacter* a_player,
		RE::ActorValue a_skill,
		float a_amount,
		RE::TESForm* a_advanceObject,
		std::uint32_t a_advanceAction)
	{
		if (a_skill == RE::ActorValue::kNone) {
			if (const auto skill = GetObjectSkill(a_advanceObject)) {
				skill->Advance(a_amount);
				return;
			}
		}

		return _UseSkill(a_player, a_skill, a_amount, a_advanceObject, a_advanceAction);
	}
}
