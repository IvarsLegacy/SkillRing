#pragma once

#include "CustomSkills/Skill.h"

namespace CustomSkills::Ring
{
	// The 18 vanilla skills in the order of the vanilla ring (index 0..17).
	inline constexpr std::array<std::string_view, 18> kVanillaOrder{
		"Enchanting"sv, "Smithing"sv, "HeavyArmor"sv, "Block"sv, "TwoHanded"sv, "OneHanded"sv,
		"Marksman"sv, "LightArmor"sv, "Sneak"sv, "Lockpicking"sv, "Pickpocket"sv, "Speechcraft"sv,
		"Alchemy"sv, "Illusion"sv, "Conjuration"sv, "Destruction"sv, "Restoration"sv, "Alteration"sv
	};

	// Builds the pages of the normal skill menu: page 0 = the 18 vanilla trees, then the custom trees in
	// groups of at most 18 ([Groups] in SkillRing.ini, the rest in "More trees" pages). Every page uses the
	// vanilla camera points, so the menu looks like vanilla on each page. Q/E (SkillRing.ini) switch pages.
	// Empty if turned off in SkillRing.ini or there are no custom trees.
	// The custom trees keep their own menus too (Custom Skill Menu, ShowMenu globals).
	// a_skillsJson: the group of an installed SKILLS.json (a mod that rebuilds the vanilla menu), or nullptr.
	// With it, page 1 is that menu as the mod made it (own skydome), the other custom trees follow on pages.
	[[nodiscard]] std::vector<std::shared_ptr<SkillGroup>> Build(
		const util::istring_map<std::shared_ptr<SkillGroup>>& a_groups,
		const std::shared_ptr<SkillGroup>& a_skillsJson);

	// keys that switch pages (DirectX scan codes; gamepad as XInput button masks), from SkillRing.ini
	struct PageKeys
	{
		std::uint32_t prev = 0x10;      // Q
		std::uint32_t next = 0x13;      // R (E is "accept" in the skill menu: it zooms into the tree)
		std::uint32_t padPrev = 0x100;  // LB
		std::uint32_t padNext = 0x200;  // RB
		bool showLabel = true;          // the page label "Q < Magic 2/3 > R" at the top ([General] bShowPageLabel)
	};
	const PageKeys& Keys();

	// Lays out the skydome for a ring of a_count trees: Point00..Point(n-1) evenly on the vanilla circle
	// (missing points are created), and the constellation pictures cImage00..17 turned along with their tree.
	// Works from the original transforms, so it can run any number of times. Main thread only.
	// a_customPage: hide the vanilla constellation pictures (they belong to the vanilla trees)
	void LayoutSkydome(RE::NiAVObject* a_root, std::uint32_t a_count, bool a_customPage);
	// a camera point past the 18 of the skydome model (free node, world transform fresh), else nullptr
	RE::NiNode* ExtraPoint(std::int32_t a_index);
}
