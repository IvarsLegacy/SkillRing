#include "BeastSkillInfo.h"

#include "CustomSkills/CustomSkillsManager.h"
#include "RE/Offset.h"
#include "Sites.h"

#include <xbyak/xbyak.h>

namespace CustomSkills
{
	void BeastSkillInfo::WriteHooks()
	{
		BeastSkillPatch();
		ZoomOutPatch();
	}

	void BeastSkillInfo::BeastSkillPatch()
	{
		auto hook1 = REL::Relocation<std::uintptr_t>(Sites::Address(Sites::BeastInitSkills1));

		util::write_disp(
			hook1.address() + 0x2,
			hook1.address() + 0x7,
			CustomSkillsManager::UseBeastSkillInfo);

		auto hook2 = REL::Relocation<std::uintptr_t>(Sites::Address(Sites::BeastInitSkills2));

		util::write_disp(
			hook2.address() + 0x2,
			hook2.address() + 0x7,
			CustomSkillsManager::UseBeastSkillInfo);
	}

	void BeastSkillInfo::ZoomOutPatch()
	{
		auto hook = REL::Relocation<std::uintptr_t>(Sites::Address(Sites::BeastHandleMovement));

		util::write_disp(
			hook.address() + 0x2,
			hook.address() + 0x7,
			CustomSkillsManager::UseBeastSkillInfo);
	}
}
