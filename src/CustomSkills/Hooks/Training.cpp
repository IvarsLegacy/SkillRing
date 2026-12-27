#include "Training.h"

#include "CustomSkills/CustomSkillsManager.h"
#include "RE/Offset.h"
#include "Sites.h"

#include <xbyak/xbyak.h>

#pragma section(".jit", execute)

namespace CustomSkills
{
	void Training::WriteHooks()
	{
		MenuSkillPatch();
		SkillNamePatch();
		MaxLevelPatch();
		IncrementSkillPatch();
	}

	void Training::MenuSkillPatch()
	{
		auto hook = REL::Relocation<std::uintptr_t>(Sites::Address(Sites::TrainingSetupMenu));

		using GetTeachesSkill_t = RE::ActorValue (RE::TESClass::*)() const;
		static REL::Relocation<GetTeachesSkill_t> _GetTeachesSkill;

		auto GetTeachesSkill = +[](const RE::TESClass* a_class) -> RE::ActorValue
		{
			if (CustomSkillsManager::IsOurTrainingMode()) {
				return static_cast<RE::ActorValue>(CUSTOM_SKILL_BASE_VALUE);
			}
			else {
				return _GetTeachesSkill(a_class);
			}
		};

		// TRAMPOLINE: 14
		auto& trampoline = SKSE::GetTrampoline();
		_GetTeachesSkill = trampoline.write_call<5>(hook.address(), GetTeachesSkill);
	}

	void Training::SkillNamePatch()
	{
		auto hook = REL::Relocation<std::uintptr_t>(Sites::Address(Sites::TrainingSkillName));

		auto GetSkillName = +[]() -> const char*
		{
			if (CustomSkillsManager::IsOurTrainingMode()) {
				return CustomSkillsManager::_trainingSkill->GetName().data();
			}
			return nullptr;
		};

		__declspec(allocate(".jit")) alignas(
			16) static constinit auto buffer = util::jit_buffer<32>();

		struct Patch : Xbyak::CodeGenerator
		{
			Patch(std::uintptr_t a_funcAddr, std::uintptr_t a_retnAddr)
				: Xbyak::CodeGenerator(buffer.size(), buffer.data())
			{
				Xbyak::Label funcLbl;
				Xbyak::Label retnLbl;

				call(ptr[rip + funcLbl]);
				add(rsp, 0x20);
				jmp(ptr[rip + retnLbl]);

				L(funcLbl);
				dq(a_funcAddr);

				L(retnLbl);
				dq(a_retnAddr);
			}
		};

		if (auto ctx = util::write_context(buffer.data(), buffer.size())) {
			auto patch = Patch(
				reinterpret_cast<std::uintptr_t>(GetSkillName),
				hook.address() + 0x6);
			patch.ready();
			assert(((patch.getSize() + 0xF) & ~0xF) == buffer.size());
		}

		// TRAMPOLINE: 8
		auto& trampoline = SKSE::GetTrampoline();
		trampoline.write_branch<6>(hook.address(), buffer.data());
	}

	void Training::MaxLevelPatch()
	{
		auto GetTrainingSkillLevel = +[](const RE::TESClass* a_class) -> std::uint32_t
		{
			if (CustomSkillsManager::IsOurTrainingMode()) {
				return CustomSkillsManager::_trainingMax;
			}
			return a_class->data.maximumTrainingLevel;
		};

		auto hook = REL::Relocation<std::uintptr_t>(Sites::Address(Sites::TrainingMaxLevel));
		REL::safe_fill(hook.address(), 0x10, REL::INT3);
		util::write_14branch(hook.address(), GetTrainingSkillLevel);
	}

	void Training::IncrementSkillPatch()
	{
		auto hook = REL::Relocation<std::uintptr_t>(Sites::Address(Sites::TrainingTrain));

		using IncrementSkill_t = void (RE::PlayerCharacter::*)(RE::ActorValue, std::uint32_t);
		static REL::Relocation<IncrementSkill_t> _IncrementSkill;

		auto IncrementSkill =
			+[](RE::PlayerCharacter* a_player, RE::ActorValue a_actorValue, std::uint32_t a_count)
		{
			if (CustomSkillsManager::IsOurTrainingMode()) {
				const auto& skill = CustomSkillsManager::_trainingSkill;
				skill->Increment(a_count);
			}
			else {
				return _IncrementSkill(a_player, a_actorValue, a_count);
			}
		};

		// TRAMPOLINE: 14
		auto& trampoline = SKSE::GetTrampoline();
		_IncrementSkill = trampoline.write_call<5>(hook.address(), IncrementSkill);
	}
}
