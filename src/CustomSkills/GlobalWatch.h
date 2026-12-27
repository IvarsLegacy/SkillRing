#pragma once

// SkillRing: replaces the per-frame polling of the Custom Skills Framework with events.
//  - ShowMenu / DebugReload / ShowLevelup globals: Papyrus GlobalVariable.SetValue (all script
//    writes to a global end there: SetValue, SetValueInt, Mod, the Value property) queues a check.
//    Missed writes (console, other plugins) are picked up when a menu closes and after loading.
//  - menu states of StatsMenu and TrainingMenu: MenuOpenCloseEvent.
namespace CustomSkills::GlobalWatch
{
	// kDataLoaded
	void Register();

	// after (re)loading the skill files
	void RebuildWatchList();

	// Papyrus registration callback
	void RegisterPapyrus(RE::BSScript::IVirtualMachine* a_vm);

	// queue a check of the watched globals on the main thread
	void QueueCheck();
}
