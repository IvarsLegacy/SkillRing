#include "Navigation.h"

#include "CustomSkills/CustomSkillsManager.h"
#include "RE/Offset.h"
#include "Sites.h"
#include "RE/StatsMenuLayout.h"

#include <xbyak/xbyak.h>

#pragma section(".jit", execute)

namespace CustomSkills
{
	void Navigation::WriteHooks()
	{
		SelectedTreePatch();
		LockRotationPatch();
		RotationSpeedPatch();
	}

	void Navigation::SelectedTreePatch()
	{
		auto hook = REL::Relocation<std::uintptr_t>(Sites::Address(Sites::NavSelectedTree));

		auto ComputeSelectedTree = +[](const RE::StatsMenu* a_menu, float a_angle) -> std::uint32_t
		{
			const float skillAngle = 360.0f / compat::StatsData(a_menu).numSelectableTrees;

			a_angle += skillAngle * 0.5f;

			if (a_angle >= 360.0f) {
				a_angle = 0.0f;
			}

			return static_cast<std::uint32_t>(a_angle / skillAngle);
		};

		struct Patch : Xbyak::CodeGenerator
		{
			Patch(std::uintptr_t a_funcAddr, std::uintptr_t a_retnAddr)
			{
				Xbyak::Label funcLbl;
				Xbyak::Label retnLbl;

				movaps(xmm1, xmm2);
				mov(rcx, rdi);
				call(ptr[rip + funcLbl]);
				mov(ebx, eax);
				jmp(ptr[rip + retnLbl]);
				nop();

				L(funcLbl);
				dq(a_funcAddr);

				L(retnLbl);
				dq(a_retnAddr);
			}
		};

		Patch
			patch{ reinterpret_cast<std::uintptr_t>(ComputeSelectedTree), Sites::Address(Sites::NavSelectedTreeRetn) };
		REL::safe_write(hook.address(), patch.getCode(), patch.getSize());
	}

	void Navigation::LockRotationPatch()
	{
		auto hook = REL::Relocation<std::uintptr_t>(Sites::Address(Sites::NavLockRotation));

		util::write_disp(
			hook.address() + 0x2,
			hook.address() + 0x7,
			CustomSkillsManager::IsSingleSkillMode);
	}

	void Navigation::RotationSpeedPatch()
	{
		auto hook = REL::Relocation<std::uintptr_t>(Sites::Address(Sites::NavRotationSpeed));

		auto ModRotationSpeed = +[](std::uint32_t a_numTrees, float a_t) -> float
		{
			return a_t * 18.0f / a_numTrees;
		};

		__declspec(allocate(".jit")) alignas(
			16) static constinit auto buffer = util::jit_buffer<48>();

		// AE: speed in xmm6, factor in xmm2, result in xmm6
		//     mulss xmm6, xmm2 / comiss xmm6, xmm8
		// SE: speed in xmm7, factor in xmm2, result in xmm2
		//     mulss xmm2, xmm7 / comiss xmm2, xmm8
		struct Patch : Xbyak::CodeGenerator
		{
			Patch(std::uintptr_t a_funcAddr, std::uintptr_t a_retnAddr)
				: Xbyak::CodeGenerator(buffer.size(), buffer.data())
			{
				Xbyak::Label funcLbl;
				Xbyak::Label retnLbl;

				mov(ecx, dword[rdi + RE::StatsMenuLayout::kNumSelectableTrees]);
				movaps(xmm1, xmm2);
				call(ptr[rip + funcLbl]);
				if (REL::Module::IsAE()) {
					mulss(xmm6, xmm0);
					comiss(xmm6, xmm8);
				}
				else {
					movaps(xmm2, xmm0);
					mulss(xmm2, xmm7);
					comiss(xmm2, xmm8);
				}
				jmp(ptr[rip + retnLbl]);

				L(funcLbl);
				dq(a_funcAddr);

				L(retnLbl);
				dq(a_retnAddr);
			}
		};

		if (auto ctx = util::write_context(buffer.data(), buffer.size())) {
			auto patch = Patch(
				reinterpret_cast<std::uintptr_t>(ModRotationSpeed),
				hook.address() + 0x8);
			patch.ready();
			assert(((patch.getSize() + 0xF) & ~0xF) == buffer.size());
		}

		// TRAMPOLINE: 8
		auto& trampoline = SKSE::GetTrampoline();
		REL::safe_fill(hook.address(), REL::NOP, 0x8);
		trampoline.write_branch<6>(hook.address(), buffer.data());
	}
}
