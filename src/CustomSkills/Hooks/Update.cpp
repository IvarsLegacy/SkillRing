#include "Update.h"

#include "CustomSkills/CustomSkillsManager.h"
#include "RE/Offset.h"
#include "Sites.h"

#include <xbyak/xbyak.h>

#pragma section(".jit", execute)

namespace CustomSkills
{
	void Update::WriteHooks()
	{
		// SkillRing: no frame hook; ShowMenu/ShowLevelup/DebugReload and the menu states are
		// handled by events (CustomSkills/Events.cpp)
		SetBeastModePatch();
		ExitModePatch();
	}

	void Update::FrameHook()
	{
		// TRAMPOLINE: 14
		auto& trampoline = SKSE::GetTrampoline();

		using DoFrame_t = void (RE::Main::*)();
		static REL::Relocation<DoFrame_t> _DoFrame;

		auto DoFrame = +[](RE::Main* a_main)
		{
			CustomSkillsManager::UpdateMenu();
			CustomSkillsManager::CheckGlobals();
			CustomSkillsManager::UpdateTraining();
			return _DoFrame(a_main);
		};

		auto hook = REL::Relocation<std::uintptr_t>(Sites::Address(Sites::UpdateOnIdle));

		_DoFrame = trampoline.write_call<5>(hook.address(), DoFrame);
	}

	void Update::SetBeastModePatch()
	{
		auto hook = REL::Relocation<std::uintptr_t>(Sites::Address(Sites::UpdateBeastMode));

		__declspec(allocate(".jit")) alignas(
			16) static constinit auto buffer = util::jit_buffer<48>();

		struct Patch : Xbyak::CodeGenerator
		{
			Patch(std::uintptr_t a_funcAddr, std::uintptr_t a_retnAddr)
				: Xbyak::CodeGenerator(buffer.size(), buffer.data())
			{
				Xbyak::Label funcLbl;
				Xbyak::Label retnLbl;

				// The Custom Skills Framework kept rcx/rdx in r12/r13 here. Those are
				// callee-saved registers of OpenStatsMenu's caller, so it saves them on
				// the stack instead (rsp is 16-byte aligned at this point).
				push(rcx);
				push(rdx);
				sub(rsp, 0x20);

				mov(cl, bl);
				call(ptr[rip + funcLbl]);

				add(rsp, 0x20);
				pop(rdx);
				pop(rcx);
				xor_(r9d, r9d);

				jmp(ptr[rip + retnLbl]);

				L(funcLbl);
				dq(a_funcAddr);

				L(retnLbl);
				dq(a_retnAddr);
			}
		};

		if (auto ctx = util::write_context(buffer.data(), buffer.size())) {
			auto patch = Patch(
				reinterpret_cast<std::uintptr_t>(&CustomSkillsManager::SetBeastMode),
				hook.address() + 0x6);
			patch.ready();
			assert(((patch.getSize() + 0xF) & ~0xF) == buffer.size());
		}

		// TRAMPOLINE: 8
		auto& trampoline = SKSE::GetTrampoline();
		trampoline.write_branch<6>(hook.address(), buffer.data());
	}

	void Update::ExitModePatch()
	{
		auto hook = REL::Relocation<std::uintptr_t>(Sites::Address(Sites::UpdateExitMode));

		static auto ExitMode = +[]()
		{
			CustomSkillsManager::SetBeastMode(false);
		};

		// TRAMPOLINE: 8
		auto& trampoline = SKSE::GetTrampoline();
		REL::safe_fill(hook.address(), REL::NOP, 0x7);
		trampoline.write_call<6>(hook.address(), ExitMode);
	}
}
