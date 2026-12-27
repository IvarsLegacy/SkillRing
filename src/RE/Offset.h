#pragma once

// SE 1.5.97 / AE 1.6.x (1.7.x uses the AE ids).
// SE ids determined by code comparison, see research/ID-MAP.md. 0 = not resolved yet:
// hooks that need such an address are skipped on that runtime.

namespace RE
{
	namespace Offset
	{
		namespace BSScaleformManager
		{
			inline constexpr auto LoadMovie = REL::RelocationID(80302, 82325);
		}

		namespace BGSPerk
		{
			inline constexpr auto BuildDescriptionString = REL::RelocationID(23356, 23826);
		}

		namespace BGSSkillPerkTreeNode
		{
			inline constexpr auto RefundPerks = REL::RelocationID(51716, 52564);
		}

		namespace CharacterProgression
		{
			inline constexpr auto GetSkillInfo = REL::RelocationID(40552, 41559);
		}

		namespace CraftingSubMenus
		{
			namespace ConstructibleObjectMenu
			{
				inline constexpr auto FinishCraftItem = REL::RelocationID(50476, 51369);
				inline constexpr auto UpdateSelectedItemDisplay = REL::RelocationID(50566, 51458);
			}
		}

		namespace LegendarySkillResetConfirmCallback
		{
			inline constexpr auto Run = REL::RelocationID(51714, 52591);
		}

		namespace Main
		{
			inline constexpr auto OnIdle = REL::RelocationID(35565, 36564);
		}

		namespace PlayerCharacter
		{
			inline constexpr auto Vtbl_ActorValueOwner = REL::RelocationID(261921, 208050);
		}

		namespace SkyrimScript
		{
			inline constexpr auto Game_IsMenuControlsEnabled = REL::RelocationID(54851, 55484);
		}

		namespace StatsMenu
		{
			inline constexpr auto BuildSnapNodes = REL::RelocationID(51667, 52540);
			inline constexpr auto CreateMenu = REL::RelocationID(51738, 52612);
			inline constexpr auto CreateStatsCamera = REL::RelocationID(51657, 52530);
			inline constexpr auto Ctor = REL::RelocationID(51636, 52508);
			inline constexpr auto DtorImpl = REL::RelocationID(51637, 52509);
			inline constexpr auto GetPerkCount = REL::RelocationID(51664, 52537);
			inline constexpr auto HandleEvent_ButtonEvent = REL::RelocationID(51647, 52520);
			inline constexpr auto HandleMovement = REL::RelocationID(51659, 52532);
			inline constexpr auto InitModel = REL::RelocationID(51658, 52531);
			inline constexpr auto InitSkills = REL::RelocationID(51652, 52525);
			inline constexpr auto InterpolateCamera = REL::RelocationID(51644, 52517);
			inline constexpr auto ModifyPerkCount = REL::RelocationID(51665, 52538);
			inline constexpr auto ProcessMessage = REL::RelocationID(51638, 52510);
			inline constexpr auto RotateSkills = REL::RelocationID(51661, 52534);
			inline constexpr auto SelectNode = REL::RelocationID(51669, 52542);
			inline constexpr auto SelectPerk = REL::RelocationID(51648, 52521);
			inline constexpr auto SelectSkill = REL::RelocationID(51666, 52539);
			inline constexpr auto SetBeastSkillInfo = REL::RelocationID(51673, 52546);
			inline constexpr auto uiLastViewedSkill = REL::RelocationID(510254, 383192);
			inline constexpr auto UpdateCurrentSkill = REL::RelocationID(51670, 52543);
			inline constexpr auto UpdateDescriptionCard = REL::RelocationID(51654, 52527);
		}

		namespace TESClass
		{
			inline constexpr auto GetTrainingSkillLevel = REL::RelocationID(23959, 24450);
		}

		namespace TESObjectBOOK
		{
			inline constexpr auto Read = REL::RelocationID(17439, 17842);
		}

		namespace TrainingMenu
		{
			inline constexpr auto SetupMenu = REL::RelocationID(51792, 52666);
			inline constexpr auto Train = REL::RelocationID(51793, 52667);
		}

		inline constexpr auto DebugMessageBox = REL::RelocationID(54737, 55376);
		inline constexpr auto FadeOutGame = REL::RelocationID(51909, 52847);
		inline constexpr auto GetActorValueInfo = REL::RelocationID(26569, 27202);
		inline constexpr auto GetActorValueName = REL::RelocationID(26561, 27192);
		inline constexpr auto GetActorValueColor = REL::RelocationID(52059, 52945);
		inline constexpr auto GetComparisonValue = REL::RelocationID(29088, 29919) /* SE by call-site match, unused */;
		inline constexpr auto IsBeastMode = REL::RelocationID(519908, 406438);
		inline constexpr auto IsInMenuMode = REL::RelocationID(0, 403435) /* unused: IsGamePaused no longer reads it */;
		inline constexpr auto IsLegendaryDifficultyAvailable = REL::RelocationID(15642, 15868);
		inline constexpr auto LastChosenMenuIndex = REL::RelocationID(510254, 383192);
		inline constexpr auto OpenStatsMenu = REL::RelocationID(51643, 52516);
		inline constexpr auto ShowHUDMessage = REL::RelocationID(50751, 51646);
		inline constexpr auto ShowTrainingMenu = REL::RelocationID(52057, 52942);
	}
}

#define STATIC_OFFSET(a_name) RE::Offset::a_name
