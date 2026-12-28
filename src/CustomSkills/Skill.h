#pragma once

#include "CustomSkills/Game.h"

namespace CustomSkills
{
	// magic number so we don't conflict with other mods using the same mechanism for AVs
	constexpr std::uint32_t CUSTOM_SKILL_BASE_VALUE = 'CSF' << 8;

	class Skill final
	{
	public:
		std::string_view GetName() const { return Info ? std::string_view(Info->fullName) : ""sv; }

		float GetLevel() const { return Level ? Level->value : 0.0f; }

		float GetProgressPercent() const { return Ratio ? Ratio->value * 100.0f : 0.0f; }

		static constexpr std::int32_t MaxLevel() { return 100; }

		void Advance(
			float a_magnitude,
			RE::TESForm* a_advanceObject,
			bool a_isSkillUse = true,
			bool a_hideNotification = false);

		void Advance(float a_magnitude);

		void Increment(std::uint32_t a_count);

		bool UpdateColor();

		std::string ID;
		std::string Description;
		RE::TESGlobal* Level = nullptr;
		RE::TESGlobal* Ratio = nullptr;
		RE::TESGlobal* ShowLevelup = nullptr;
		RE::TESGlobal* Legendary = nullptr;
		RE::TESGlobal* Color = nullptr;
		RE::ActorValueInfo* Info = nullptr;
		RE::TESForm* AdvanceObject = nullptr;
		std::string ColorStr;
		std::int32_t ColorLast = -1;
		bool EnableXPPerRank = false;
	};

	class SkillGroup final
	{
	public:
		std::string Skydome;
		std::uint32_t CameraRightPoint = 2;
		std::uint32_t LastSelectedTree = 0;
		RE::TESGlobal* OpenMenu = nullptr;
		RE::TESGlobal* PerkPoints = nullptr;
		RE::TESGlobal* DebugReload = nullptr;
		std::vector<std::shared_ptr<Skill>> Skills;
		std::vector<RE::ActorValue> ActorValues;

		// SkillRing: the generated ring of the normal skill menu (vanilla and custom trees).
		// TreePerkPoints[i] is the own perk point global of tree i, nullptr = the player's perk points.
		bool IsRing = false;
		// SkillRing: page 1 taken from an installed SKILLS.json (read at runtime from the user's own mod):
		// keeps that file's skydome model and camera points, the ring layout is not applied
		bool OwnSkydome = false;
		std::vector<RE::TESGlobal*> TreePerkPoints;
		// SkillRing: name of this page of the normal skill menu (vanilla page or a group of custom trees)
		std::string PageName;
	};
}
