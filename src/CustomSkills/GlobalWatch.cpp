#include "GlobalWatch.h"

#include "CustomSkillsManager.h"
#include "Ring.h"

#include <shared_mutex>
#include <unordered_set>

namespace CustomSkills::GlobalWatch
{
	namespace
	{
		std::shared_mutex g_watchLock;
		std::unordered_set<RE::TESGlobal*> g_watched;
		std::atomic<bool> g_checkQueued{ false };

		// Same as the game's native (SE 1.5.97, RVA 0x988450, read in the disassembly):
		// a constant global is left alone with an error on the stack, otherwise the value is set.
		void SetValue(RE::BSScript::IVirtualMachine* a_vm, RE::VMStackID a_stackID, RE::TESGlobal* a_self, float a_value)
		{
			if (!a_self) {
				return;
			}
			if (a_self->formFlags & RE::TESGlobal::RecordFlags::kConstant) {
				if (a_vm) {
					a_vm->TraceStack("Cannot set the value of a constant GlobalVariable", a_stackID, RE::BSScript::ErrorLogger::Severity::kError);
				}
				return;
			}

			a_self->value = a_value;

			if (a_value > 0.0f) {
				bool watched = false;
				{
					std::shared_lock lock{ g_watchLock };
					watched = g_watched.contains(a_self);
				}
				if (watched) {
					QueueCheck();
				}
			}
		}

		class MenuSink final : public RE::BSTEventSink<RE::MenuOpenCloseEvent>
		{
		public:
			static MenuSink* Get()
			{
				static MenuSink sink;
				return std::addressof(sink);
			}

			RE::BSEventNotifyControl ProcessEvent(const RE::MenuOpenCloseEvent* a_event, RE::BSTEventSource<RE::MenuOpenCloseEvent>*) override
			{
				if (!a_event) {
					return RE::BSEventNotifyControl::kContinue;
				}

				const bool opening = a_event->opening;
				if (a_event->menuName == RE::StatsMenu::MENU_NAME) {
					SKSE::GetTaskInterface()->AddTask([opening]() { CustomSkillsManager::OnStatsMenuEvent(opening); });
				}
				else if (a_event->menuName == RE::TrainingMenu::MENU_NAME) {
					SKSE::GetTaskInterface()->AddTask([opening]() { CustomSkillsManager::OnTrainingMenuEvent(opening); });
				}

				if (!opening) {
					QueueCheck();
				}
				return RE::BSEventNotifyControl::kContinue;
			}
		};

		// Q/E (SkillRing.ini) in the normal skill menu: previous / next page. Only key-down events of the
		// two keys do anything; the sink is the game's own input event dispatch, nothing is polled.
		class InputSink final : public RE::BSTEventSink<RE::InputEvent*>
		{
		public:
			static InputSink* Get()
			{
				static InputSink sink;
				return std::addressof(sink);
			}

			RE::BSEventNotifyControl ProcessEvent(RE::InputEvent* const* a_event, RE::BSTEventSource<RE::InputEvent*>*) override
			{
				if (!a_event || CustomSkillsManager::_ringPages.size() < 2) {
					return RE::BSEventNotifyControl::kContinue;
				}
				for (auto e = *a_event; e; e = e->next) {
					const auto button = e->AsButtonEvent();
					if (!button || !button->IsDown()) {
						continue;
					}
					const auto& keys = Ring::Keys();
					const auto code = button->GetIDCode();
					int dir = 0;
					if (button->GetDevice() == RE::INPUT_DEVICE::kKeyboard) {
						dir = code == keys.prev ? -1 : code == keys.next ? 1 : 0;
					}
					else if (button->GetDevice() == RE::INPUT_DEVICE::kGamepad) {
						dir = code == keys.padPrev ? -1 : code == keys.padNext ? 1 : 0;
					}
					if (dir != 0 && RE::UI::GetSingleton()->IsMenuOpen(RE::StatsMenu::MENU_NAME)) {
						SKSE::GetTaskInterface()->AddTask([dir]() { CustomSkillsManager::SwitchRingPage(dir); });
					}
				}
				return RE::BSEventNotifyControl::kContinue;
			}
		};
	}

	void QueueCheck()
	{
		if (g_checkQueued.exchange(true)) {
			return;  // one check is already on its way
		}
		SKSE::GetTaskInterface()->AddTask(
			[]()
			{
				g_checkQueued = false;
				CustomSkillsManager::CheckGlobals();
			});
	}

	void Register()
	{
		if (const auto ui = RE::UI::GetSingleton()) {
			ui->AddEventSink<RE::MenuOpenCloseEvent>(MenuSink::Get());
		}
		if (const auto input = RE::BSInputDeviceManager::GetSingleton()) {
			input->AddEventSink<RE::InputEvent*>(InputSink::Get());
		}
	}

	void RebuildWatchList()
	{
		std::unordered_set<RE::TESGlobal*> watched;
		for (const auto global : CustomSkillsManager::GetWatchedGlobals()) {
			if (global) {
				watched.insert(global);
			}
		}

		std::unique_lock lock{ g_watchLock };
		g_watched = std::move(watched);
		logger::info("Watching {} globals (ShowMenu, DebugReload, ShowLevelup)"sv, g_watched.size());
	}

	void RegisterPapyrus(RE::BSScript::IVirtualMachine* a_vm)
	{
		// the game registers it callable from tasklets as well
		a_vm->RegisterFunction("SetValue"sv, "GlobalVariable"sv, SetValue, true);
	}
}
