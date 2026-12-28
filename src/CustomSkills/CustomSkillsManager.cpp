#include "CustomSkillsManager.h"

#include "Game.h"
#include "RE/Offset.h"
#include "Settings.h"
#include "Ring.h"
#include "GlobalWatch.h"

#include "SkillDecay_API.h"
#include <xbyak/xbyak.h>

namespace CustomSkills
{
	void CustomSkillsManager::Initialize()
	{
		// TRAMPOLINE: 6
		auto& trampoline = SKSE::GetTrampoline();
		IsSingleSkillMode = reinterpret_cast<std::uintptr_t>(trampoline.allocate(1));
		UseBeastSkillInfo = reinterpret_cast<std::uintptr_t>(trampoline.allocate(1));
		CameraRightPoint = reinterpret_cast<std::uintptr_t>(trampoline.allocate(4));
		UpdateVars();
	}

	void CustomSkillsManager::LoadSkills()
	{
		_groupIds = Settings::ReadSkills();
		_skillIds.clear();
		_requirementSkills.clear();

		for (const auto& [key, group] : _groupIds) {
			for (std::size_t i = 0; i < group->Skills.size(); ++i) {
				const auto& skill = group->Skills[i];
				if (!skill)
					continue;

				const auto& id = !skill->ID.empty() ? skill->ID : key;
				_skillIds.emplace(id, std::make_pair(group, i));

				if (skill->Level && skill->Level->type == RE::TESGlobal::Type::kShort) {
					_requirementSkills.emplace(skill->Level, skill);

					SkillDecay::RegisterCustomSkill(
						id.c_str(),
						group->ActorValues[i],
						skill->Info,
						skill->Level,
						skill->Ratio,
						true,
						skill->Legendary,
						nullptr,
						0);
				}
			}
		}
		// SkillRing: without an installed SKILLS.json the normal skill menu gets the ring of
		// vanilla and custom trees. Built after the loop above, so skill ids keep pointing to
		// their own groups (ShowMenu and OpenCustomSkillMenu still open a tree's own menu).
		// An installed SKILLS.json (a mod that rebuilds the vanilla menu) becomes page 1 as it is.
		_ringPages.clear();
		if (const auto it = _groupIds.find("SKILLS"s); it == _groupIds.end()) {
			_ringPages = Ring::Build(_groupIds, nullptr);
			if (!_ringPages.empty()) {
				_groupIds.emplace("SKILLS"s, _ringPages.front());
			}
		}
		else {
			logger::info("Ring: a SKILLS.json is installed, it is page 1 of the normal skill menu"sv);
			_ringPages = Ring::Build(_groupIds, it->second);
		}

		GlobalWatch::RebuildWatchList();
	}

	std::vector<RE::TESGlobal*> CustomSkillsManager::GetWatchedGlobals()
	{
		std::vector<RE::TESGlobal*> out;
		for (const auto& [key, group] : _groupIds) {
			if (!group)
				continue;
			out.push_back(group->OpenMenu);
			out.push_back(group->DebugReload);
			for (const auto& sk : group->Skills) {
				if (sk)
					out.push_back(sk->ShowLevelup);
			}
		}
		return out;
	}

	namespace
	{
		// page name of the normal skill menu, a plain text line under the perk point box, e.g. "Q  <  Magic 2/3  >  R"
		// returns false if the menu's movie is not there yet
		bool ShowPageLabel(RE::StatsMenu* a_menu, const std::shared_ptr<SkillGroup>& a_page, std::size_t a_index, std::size_t a_count)
		{
			const auto movie = a_menu ? a_menu->uiMovie : nullptr;
			if (!movie) {
				return false;
			}
			RE::GFxValue root;
			if (!movie->GetVariable(&root, "_root") || !root.IsObject()) {
				logger::warn("Ring: page label: no _root"sv);
				return true;
			}
			const auto rect = movie->GetVisibleFrameRect();
			const double width = rect.right - rect.left;
			const double height = rect.bottom - rect.top;
			const double boxW = width * 0.5;
			const double boxH = height * 0.06;

			RE::GFxValue field;
			std::array<RE::GFxValue, 6> args{ RE::GFxValue("srPageLabel"), RE::GFxValue(16000.0),
				RE::GFxValue(rect.left + (width - boxW) / 2.0), RE::GFxValue(rect.top + height * 0.185),
				RE::GFxValue(boxW), RE::GFxValue(boxH) };
			root.Invoke("createTextField", &field, args);
			if (!field.IsObject()) {
				// Flash 7 movies return nothing from createTextField: look the field up by its name
				root.GetMember("srPageLabel", &field);
			}
			if (!field.IsObject()) {
				logger::warn("Ring: page label could not be created (rect {:.0f}x{:.0f})"sv, width, height);
				return true;
			}
			logger::info("Ring: page label '{}' {}/{} (stage {:.0f},{:.0f} {:.0f}x{:.0f})"sv, a_page->PageName, a_index + 1, a_count, rect.left, rect.top, width, height);
			RE::GFxValue format;
			movie->CreateObject(&format, "TextFormat");
			if (format.IsObject()) {
				format.SetMember("font", RE::GFxValue("$EverywhereBoldFont"));
				format.SetMember("size", RE::GFxValue(height * 0.032));
				format.SetMember("color", RE::GFxValue(0xFFFFFF));
				format.SetMember("align", RE::GFxValue("center"));
				format.SetMember("letterSpacing", RE::GFxValue(1.5));
				std::array<RE::GFxValue, 1> fmt{ format };
				field.Invoke("setNewTextFormat", nullptr, fmt);
			}
			field.SetMember("embedFonts", RE::GFxValue(true));
			field.SetMember("selectable", RE::GFxValue(false));

			const auto& keys = Ring::Keys();
			const auto keyName = [](std::uint32_t a_code) -> std::string {
				switch (a_code) {
				case 0x10: return "Q";
				case 0x12: return "E";
				case 0x13: return "R";
				case 0x2C: return "Z";
				case 0x2E: return "C";
				default: return std::format("[{}]", a_code);
				}
			};
			static std::string text;  // GFx keeps its own copy; static only so the c_str stays valid during the call
			text = std::format("{}   <   {}  {}/{}   >   {}", keyName(keys.prev), a_page->PageName, a_index + 1, a_count, keyName(keys.next));
			field.SetMember("text", RE::GFxValue(text.c_str()));
			return true;
		}
	}

	void CustomSkillsManager::SetPageLabelVisible(bool a_visible)
	{
		if (!_labelMenu) {
			return;
		}
		const auto ui = RE::UI::GetSingleton();
		const auto menu = ui ? ui->GetMenu<RE::StatsMenu>() : nullptr;
		if (menu && menu.get() == _labelMenu && menu->uiMovie) {
			menu->uiMovie->SetVariable("_root.srPageLabel._visible", RE::GFxValue(a_visible));
		}
	}

	void CustomSkillsManager::OnSkillMenuSetup(RE::StatsMenu* a_menu)
	{
		if (!a_menu || a_menu == _labelMenu || _ringPages.size() < 2 || !IsOurMenuMode() || !_menuSkills->IsRing || !Ring::Keys().showLabel) {
			return;
		}
		const auto it = std::ranges::find(_ringPages, _menuSkills);
		if (it == _ringPages.end()) {
			return;
		}
		if (ShowPageLabel(a_menu, _menuSkills, static_cast<std::size_t>(it - _ringPages.begin()), _ringPages.size())) {
			_labelMenu = a_menu;
		}
	}

	void CustomSkillsManager::OnStatsMenuEvent(bool a_opening)
	{
		if (a_opening) {
			if (_menuState == MenuState::WaitingToOpen) {
				SetMenuState(MenuState::Open);
			}
		}
		else {
			if (_menuState != MenuState::None) {
				SetMenuState(MenuState::None);
				_menuSkills = nullptr;
			}
			_labelMenu = nullptr;
			// page switch: the menu was closed to open it again with the next page
			if (_pendingPage >= 0) {
				const auto page = static_cast<std::size_t>(_pendingPage);
				_pendingPage = -1;
				if (page < _ringPages.size()) {
					OpenStatsMenu(_ringPages[page]);
				}
			}
		}
	}

	void CustomSkillsManager::SwitchRingPage(int a_direction)
	{
		if (_ringPages.size() < 2 || _pendingPage >= 0 || !IsOurMenuMode() || !_menuSkills->IsRing ||
			_menuState != MenuState::Open) {
			return;
		}
		const auto ui = RE::UI::GetSingleton();
		if (!ui || ui->IsMenuOpen(RE::MessageBoxMenu::MENU_NAME) || ui->IsMenuOpen(RE::LevelUpMenu::MENU_NAME)) {
			return;
		}
		const auto menu = ui->GetMenu<RE::StatsMenu>();
		if (!menu) {
			return;
		}
		// menu state, 8 bytes before selectedTree on SE/AE/1.7 (0 normal, 1 zoomed into a tree, 2/3 fading):
		// only in the normal ring view. CommonLib forks name it differently (zoomed / menuState).
		const auto& data = compat::StatsData(menu.get());
		const auto state = *reinterpret_cast<const std::uint32_t*>(reinterpret_cast<const std::byte*>(&data.selectedTree) - 8);
		if (state != 0) {
			return;
		}
		const auto it = std::ranges::find(_ringPages, _menuSkills);
		if (it == _ringPages.end()) {
			return;
		}
		const auto count = static_cast<std::int64_t>(_ringPages.size());
		const auto current = static_cast<std::int64_t>(it - _ringPages.begin());
		const auto next = static_cast<std::size_t>(((current + a_direction) % count + count) % count);
		logger::info("Ring: page {} -> {} '{}'"sv, current, next, _ringPages[next]->PageName);
		_ringPage = next;
		_pendingPage = static_cast<std::int32_t>(next);
		CloseStatsMenu();
	}

	void CustomSkillsManager::OnTrainingMenuEvent(bool a_opening)
	{
		if (a_opening) {
			if (_trainingState == MenuState::WaitingToOpen) {
				SetTrainingState(MenuState::Open);
			}
		}
		else if (_trainingState != MenuState::None) {
			SetTrainingState(MenuState::None);
			_trainingSkill = nullptr;
			_trainingMax = 0;
		}
	}

	RE::TESGlobal* CustomSkillsManager::GetPerkPointsGlobal()
	{
		if (!IsOurMenuMode()) {
			return nullptr;
		}
		if (!_menuSkills->IsRing) {
			return _menuSkills->PerkPoints;
		}

		// ring: the own perk points of the selected tree, if it has any
		const auto ui = RE::UI::GetSingleton();
		const auto menu = ui ? ui->GetMenu<RE::StatsMenu>() : nullptr;
		if (!menu) {
			return nullptr;
		}
		const auto selected = compat::StatsData(menu.get()).selectedTree;
		return selected < _menuSkills->TreePerkPoints.size() ? _menuSkills->TreePerkPoints[selected] : nullptr;
	}

	void CustomSkillsManager::CloseStatsMenu()
	{
		if (const auto uiMessageQueue = RE::UIMessageQueue::GetSingleton()) {
			SetMenuState(MenuState::WaitingToClose);
			uiMessageQueue
				->AddMessage(RE::StatsMenu::MENU_NAME, RE::UI_MESSAGE_TYPE::kHide, nullptr);
		}
	}

	void CustomSkillsManager::OpenStatsMenu(std::shared_ptr<SkillGroup> a_group, bool a_fadeOut)
	{
		if (!a_group || a_group->Skills.empty()) {
			return;
		}

		_menuSkills = a_group;
		SetMenuState(MenuState::WaitingToOpen);

		// Opening from the tween menu fades the world out; doing the same here keeps
		// the dome background solid, exactly like the vanilla way in (Tab, Skills).
		if (a_fadeOut) {
			Game::FadeOutGame(true, true, 1.0f, true, 0.0f);
		}
		Game::OpenStatsMenu(false);
	}

	void CustomSkillsManager::ShowTrainingMenu(
		std::shared_ptr<Skill> a_skill,
		std::uint32_t a_maxLevel,
		RE::Actor* a_trainer)
	{
		if (!a_skill->Info || !a_skill->Info->skill)
			return;

		_trainingSkill = a_skill;
		_trainingMax = a_maxLevel;
		SetTrainingState(MenuState::WaitingToOpen);

		Game::ShowTrainingMenu(a_trainer);
	}

	void CustomSkillsManager::NotifyOpeningSkills()
	{
		if (!IsBeastMode() && _menuState != MenuState::WaitingToOpen) {
			if (!_ringPages.empty()) {
				// the normal skill menu opens on the page it was left on
				_menuSkills = _ringPages[(std::min)(_ringPage, _ringPages.size() - 1)];
				SetMenuState(MenuState::WaitingToOpen);
			}
			else if (const auto it = _groupIds.find("SKILLS"s); it != _groupIds.end() && it->second) {
				_menuSkills = it->second;
				SetMenuState(MenuState::WaitingToOpen);
			}
		}

		_cImageControllers.clear();
		_cImageControllers.resize((std::max)(GetCurrentSkillCount(), 2U));
	}

	bool CustomSkillsManager::IsMenuControlsEnabled()
	{
		static REL::Relocation<bool(RE::BSScript::IVirtualMachine*, std::uint32_t, void*)> func{
			STATIC_OFFSET(SkyrimScript::Game_IsMenuControlsEnabled)
		};
		return func(nullptr, 0, nullptr);
	}

	bool CustomSkillsManager::IsStatsMenuOpen()
	{
		return RE::UI::GetSingleton()->IsMenuOpen(RE::StatsMenu::MENU_NAME);
	}

	std::uint32_t CustomSkillsManager::GetCurrentSkillCount()
	{
		if (IsOurMenuMode()) {
			return static_cast<std::uint32_t>(_menuSkills->Skills.size());
		}
		else if (IsBeastMode()) {
			return 2;
		}
		else {
			return 18;
		}
	}

	std::uint32_t CustomSkillsManager::GetCurrentPerkPoints()
	{
		if (const auto perkPoints = GetPerkPointsGlobal()) {
			{
				auto v = perkPoints->value;

				if (v <= 0) {
					return 0;
				}

				if (v > 255) {
					return 255;
				}

				return static_cast<std::uint32_t>(v);
			}
		}

		if (const auto player = RE::PlayerCharacter::GetSingleton()) {
			auto* const playerData = std::addressof(player->GetGameStatsData());
			return static_cast<std::uint32_t>(playerData->perkCount);
		}

		return 0;
	}

	void CustomSkillsManager::SetCurrentPerkPoints(std::uint8_t a_value)
	{
		if (const auto perkPoints = GetPerkPointsGlobal()) {
			perkPoints->value = a_value;
			return;
		}

		if (const auto player = RE::PlayerCharacter::GetSingleton()) {
			auto* const playerData = std::addressof(player->GetGameStatsData());
			playerData->perkCount = a_value;
		}
	}

	void CustomSkillsManager::SetMenuState(MenuState a_state)
	{
		_menuState = a_state;
		UpdateVars();
	}

	void CustomSkillsManager::SetTrainingState(MenuState a_state)
	{
		_trainingState = a_state;
	}

	void CustomSkillsManager::SetBeastMode(bool a_beastMode)
	{
		REL::Relocation<bool*> isBeastMode{ STATIC_OFFSET(IsBeastMode) };
		*isBeastMode.get() = a_beastMode;
		UpdateVars();
	}

	bool CustomSkillsManager::IsOurMenuMode()
	{
		return _menuState != MenuState::None && _menuSkills != nullptr;
	}

	bool CustomSkillsManager::IsBeastMode()
	{
		REL::Relocation<bool*> isBeastMode{ STATIC_OFFSET(IsBeastMode) };
		return *isBeastMode.get();
	}

	bool CustomSkillsManager::IsOurTrainingMode()
	{
		return _trainingState != MenuState::None && _trainingSkill != nullptr;
	}

	float CustomSkillsManager::GetSkillLevel(RE::ActorValue a_skill)
	{
		if (const auto skill = GetCurrentSkill(a_skill)) {
			return skill->GetLevel();
		}

		const auto playerCharacter = RE::PlayerCharacter::GetSingleton();
		return playerCharacter->AsActorValueOwner()->GetActorValue(a_skill);
	}

	float CustomSkillsManager::GetSkillProgressPercent(RE::ActorValue a_skill)
	{
		if (const auto skill = GetCurrentSkill(a_skill)) {
			return skill->Ratio ? skill->Ratio->value * 100.0f : 0.0f;
		}

		// WerewolfPerks / VampirePerks store skill progress
		const auto playerCharacter = RE::PlayerCharacter::GetSingleton();
		return playerCharacter->AsActorValueOwner()->GetActorValue(a_skill);
	}

	float CustomSkillsManager::GetBaseSkillLevel(RE::ActorValue a_skill)
	{
		if (const auto skill = GetCurrentSkill(a_skill)) {
			return skill->GetLevel();
		}

		const auto playerCharacter = RE::PlayerCharacter::GetSingleton();
		return playerCharacter->AsActorValueOwner()->GetBaseActorValue(a_skill);
	}

	std::shared_ptr<SkillGroup> CustomSkillsManager::FindSkillMenu(std::string_view a_key)
	{
		if (const auto i = _groupIds.find(a_key); i != _groupIds.end()) {
			return i->second;
		}

		return nullptr;
	}

	std::shared_ptr<Skill> CustomSkillsManager::FindSkill(std::string_view a_key)
	{
		if (const auto i = _skillIds.find(a_key); i != _skillIds.end()) {
			const auto& [group, index] = i->second;
			return group->Skills[index];
		}

		return nullptr;
	}

	auto CustomSkillsManager::FindSkillOrigin(std::string_view a_key)
		-> std::pair<std::shared_ptr<SkillGroup>, std::size_t>
	{
		if (const auto i = _skillIds.find(a_key); i != _skillIds.end()) {
			return i->second;
		}

		return {};
	}

	std::shared_ptr<Skill> CustomSkillsManager::FindSkillFromGlobalLevel(RE::TESGlobal* a_global)
	{
		const auto it = _requirementSkills.find(a_global);
		return it != _requirementSkills.end() ? it->second : nullptr;
	}

	std::shared_ptr<Skill> CustomSkillsManager::GetCurrentSkill(RE::ActorValue a_value)
	{
		const std::uint32_t index = util::to_underlying(a_value) - CUSTOM_SKILL_BASE_VALUE;

		if (_menuSkills && index < _menuSkills->Skills.size()) {
			return _menuSkills->Skills[index];
		}
		else if (_trainingSkill && index == 0) {
			return _trainingSkill;
		}

		return nullptr;
	}

	void CustomSkillsManager::CheckGlobals()
	{
		if (RE::Main::GetSingleton()->freezeTime || RE::UI::GetSingleton()->GameIsPaused()) {
			return;
		}

		// Don't update anything if we are already in menu or the menu controls are disabled. This
		// is usually when some special game event is taking place.
		if (IsStatsMenuOpen() || !IsMenuControlsEnabled()) {
			return;
		}

		bool reload = false;
		for (const auto& [key, group] : _groupIds) {
			if (!group)
				continue;

			if (group->OpenMenu) {
				const auto amt = static_cast<std::int16_t>(group->OpenMenu->value);
				if (amt > 0) {
					group->OpenMenu->value = 0;

					OpenStatsMenu(group);
					return;
				}
			}

			if (group->DebugReload) {
				if (group->DebugReload->value > 0) {
					group->DebugReload->value = 0;

					reload = true;
					break;
				}
			}

			for (const auto& sk : group->Skills) {
				if (sk && sk->ShowLevelup) {
					const auto amt = static_cast<std::int16_t>(sk->ShowLevelup->value);
					if (amt > 0) {
						sk->ShowLevelup->value = 0;

						Game::ShowSkillIncreasedMessage(sk->GetName(), amt);
						GlobalWatch::QueueCheck();  // more may be pending; one message per check
						return;
					}
				}
			}
		}

		if (reload && !IsStatsMenuOpen()) {
			LoadSkills();
		}
	}

	void CustomSkillsManager::UpdateMenu()
	{
		bool closed = false;
		switch (_menuState) {
		case MenuState::None:
			break;

		case MenuState::WaitingToOpen:
			if (IsStatsMenuOpen()) {
				SetMenuState(MenuState::Open);
			}
			break;

		case MenuState::Open:
			if (!IsStatsMenuOpen()) {
				closed = true;
				SetMenuState(MenuState::None);
				_menuSkills = nullptr;
			}
			break;

		case MenuState::WaitingToClose:
			if (!IsStatsMenuOpen()) {
				closed = true;
				SetMenuState(MenuState::None);
				_menuSkills = nullptr;
			}
			break;
		}
	}

	void CustomSkillsManager::UpdateVars()
	{
		const bool modeOn = _menuState != MenuState::None && _menuSkills != nullptr;
		if (modeOn) {
			*IsSingleSkillMode = _menuSkills->Skills.size() <= 1;
			*UseBeastSkillInfo = _menuSkills->Skills.size() == 1 &&
				(_menuSkills->Skills[0]
					 ? _menuSkills->Skills[0]->Level == nullptr
					 : (_menuSkills->ActorValues[0] == RE::ActorValue::kWerewolfPerks ||
						_menuSkills->ActorValues[0] == RE::ActorValue::kVampirePerks));
			*CameraRightPoint = _menuSkills->CameraRightPoint;
		}
		else {
			const bool beastMode = IsBeastMode();
			*IsSingleSkillMode = beastMode;
			*UseBeastSkillInfo = beastMode;
			*CameraRightPoint = beastMode ? 2 : 1;
		}
	}

	void CustomSkillsManager::UpdateTraining()
	{
		const bool isMenuOpen = RE::UI::GetSingleton()->IsMenuOpen(RE::TrainingMenu::MENU_NAME);
		switch (_trainingState) {
		case MenuState::None:
			break;

		case MenuState::WaitingToOpen:
			if (isMenuOpen) {
				SetTrainingState(MenuState::Open);
			}
			break;

		case MenuState::Open:
			if (!isMenuOpen) {
				SetTrainingState(MenuState::None);
				_trainingSkill = nullptr;
				_trainingMax = 0;
			}
			break;

		case MenuState::WaitingToClose:
			if (!isMenuOpen) {
				SetTrainingState(MenuState::None);
				_trainingSkill = nullptr;
				_trainingMax = 0;
			}
			break;
		}
	}
}
