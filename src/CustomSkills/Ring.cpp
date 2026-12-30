#include "Ring.h"

#ifdef max
#	undef max
#endif
#ifdef min
#	undef min
#endif
#include <SimpleIni.h>

// SkillRing part of the framework: puts every custom skill tree into the normal skill menu.
// Done in memory at kDataLoaded; no SKILLS.json is written. A SKILLS.json that a user or mod
// installed still wins (the caller only builds the ring if there is none).

namespace CustomSkills::Ring
{
	namespace
	{
		struct Group
		{
			std::string name;
			std::vector<std::string> members;  // skill ids, skill names or file keys, lower case
		};

		struct Settings
		{
			bool enabled = true;
			std::vector<std::string> exclude;  // skill ids, skill names or file keys, lower case
			std::vector<Group> groups;         // [Groups], in file order
			std::string moreName = "More trees";
		};

		PageKeys g_keys;

		std::string Lower(std::string_view a_text)
		{
			std::string out{ a_text };
			std::ranges::transform(out, out.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
			return out;
		}

		std::string Trim(std::string_view a_text)
		{
			const auto first = a_text.find_first_not_of(" \t");
			if (first == std::string_view::npos)
				return {};
			const auto last = a_text.find_last_not_of(" \t");
			return std::string{ a_text.substr(first, last - first + 1) };
		}

		std::vector<std::string> SplitLower(std::string_view a_list)
		{
			std::vector<std::string> out;
			std::size_t pos = 0;
			while (pos <= a_list.size()) {
				const auto comma = a_list.find(',', pos);
				const auto item = Trim(a_list.substr(pos, comma == std::string_view::npos ? std::string_view::npos : comma - pos));
				if (!item.empty())
					out.push_back(Lower(item));
				if (comma == std::string_view::npos)
					break;
				pos = comma + 1;
			}
			return out;
		}

		Settings ReadSettings()
		{
			Settings s;
			CSimpleIniA ini;
			ini.SetUnicode();
			std::string list = "Hunterdummy";
			if (ini.LoadFile("Data/SKSE/Plugins/SkillRing.ini") >= 0) {
				s.enabled = ini.GetBoolValue("General", "bEnabled", true);
				g_keys.showLabel = ini.GetBoolValue("General", "bShowPageLabel", true);
				list = ini.GetValue("General", "sExclude", "Hunterdummy");
				s.moreName = ini.GetValue("Groups", "sMoreTreesName", "More trees");
				g_keys.prev = static_cast<std::uint32_t>(ini.GetLongValue("Keys", "iPreviousPage", 0x10));
				g_keys.next = static_cast<std::uint32_t>(ini.GetLongValue("Keys", "iNextPage", 0x13));
				g_keys.padPrev = static_cast<std::uint32_t>(ini.GetLongValue("Keys", "iPadPreviousPage", 0x100));
				g_keys.padNext = static_cast<std::uint32_t>(ini.GetLongValue("Keys", "iPadNextPage", 0x200));

				CSimpleIniA::TNamesDepend keys;
				ini.GetAllKeys("Groups", keys);
				keys.sort(CSimpleIniA::Entry::LoadOrder());
				for (const auto& key : keys) {
					if (::_stricmp(key.pItem, "sMoreTreesName") == 0)
						continue;
					Group g;
					g.name = key.pItem;
					g.members = SplitLower(ini.GetValue("Groups", key.pItem, ""));
					if (!g.members.empty())
						s.groups.push_back(std::move(g));
				}
			}
			else {
				logger::info("SkillRing.ini not found, using defaults"sv);
			}
			s.exclude = SplitLower(list);
			return s;
		}

		bool Matches(const std::vector<std::string>& a_list, std::initializer_list<std::string_view> a_keys)
		{
			for (const auto key : a_keys) {
				if (!key.empty() && std::ranges::find(a_list, Lower(key)) != a_list.end())
					return true;
			}
			return false;
		}

		struct Tree
		{
			std::shared_ptr<Skill> skill;
			RE::TESGlobal* perkPoints = nullptr;
			std::string id;
			std::string name;
			std::string key;
			bool used = false;
		};

		std::shared_ptr<SkillGroup> NewPage(std::string a_name)
		{
			auto page = std::make_shared<SkillGroup>();
			page->IsRing = true;
			page->CameraRightPoint = 1;  // vanilla skill menu camera; Skydome empty = vanilla skydome
			page->PageName = std::move(a_name);
			return page;
		}

		void AddTree(SkillGroup& a_page, const Tree& a_tree)
		{
			// tree i of a page has actor value CUSTOM_SKILL_BASE_VALUE + i (GetCurrentSkill relies on it)
			a_page.ActorValues.push_back(static_cast<RE::ActorValue>(CUSTOM_SKILL_BASE_VALUE + static_cast<std::uint32_t>(a_page.Skills.size())));
			a_page.Skills.push_back(a_tree.skill);
			a_page.TreePerkPoints.push_back(a_tree.perkPoints);
		}
	}

	const PageKeys& Keys()
	{
		return g_keys;
	}

	std::vector<std::shared_ptr<SkillGroup>> Build(const util::istring_map<std::shared_ptr<SkillGroup>>& a_groups,
		const std::shared_ptr<SkillGroup>& a_skillsJson)
	{
		const auto settings = ReadSettings();
		if (!settings.enabled) {
			logger::info("Ring: off in SkillRing.ini, the normal skill menu stays vanilla"sv);
			return {};
		}

		// every custom tree that can go into the normal skill menu, ordered by file key (stable)
		// trees that an installed SKILLS.json already puts on page 1
		std::vector<std::string> onFirstPage;
		if (a_skillsJson) {
			for (const auto& skill : a_skillsJson->Skills) {
				if (skill && !skill->ID.empty())
					onFirstPage.push_back(Lower(skill->ID));
			}
		}

		std::vector<Tree> trees;
		for (const auto& [key, group] : a_groups) {
			if (!group || group == a_skillsJson)
				continue;
			for (const auto& skill : group->Skills) {
				if (!skill)
					continue;  // vanilla entry of a mixed group
				if (!skill->ID.empty() && std::ranges::find(onFirstPage, Lower(skill->ID)) != onFirstPage.end())
					continue;  // already on page 1 (SKILLS.json)
				Tree t;
				t.skill = skill;
				t.perkPoints = group->PerkPoints;
				t.id = !skill->ID.empty() ? skill->ID : std::string(key);
				t.name = std::string(skill->GetName());
				t.key = std::string(key);

				if (Matches(settings.exclude, { t.id, t.name, t.key })) {
					logger::info("Ring: skip {} ({}) - excluded in SkillRing.ini"sv, t.name, t.key);
					continue;
				}
				if (!skill->Info || !skill->Info->perkTree) {
					logger::info("Ring: skip {} ({}) - no perk tree"sv, t.name, t.key);
					continue;
				}
				// a tree without a level global is a perk-point tree like the werewolf tree (Custom Skills Framework
				// shows it without a level). 1.0.0/1.0.1 left these out (Nexus report 29.12.: Ascension, Destiny, ...).
				if (!skill->Level)
					logger::info("Ring: {} ({}) has no skill level, shown like the werewolf tree"sv, t.name, t.key);
				trees.push_back(std::move(t));
			}
		}

		if (trees.empty()) {
			logger::info("Ring: no custom trees found, the normal skill menu stays {}"sv, a_skillsJson ? "as the SKILLS.json makes it" : "vanilla");
			return {};
		}

		std::vector<std::shared_ptr<SkillGroup>> pages;

		if (a_skillsJson) {
			// page 1 = the menu of the installed SKILLS.json, unchanged (its own skydome and tree count)
			a_skillsJson->IsRing = true;
			a_skillsJson->OwnSkydome = true;
			a_skillsJson->PageName = "Skyrim";
			a_skillsJson->TreePerkPoints.assign(a_skillsJson->Skills.size(), a_skillsJson->PerkPoints);
			pages.push_back(a_skillsJson);
		}
		else {
			auto vanilla = NewPage("Skyrim");
			for (const auto name : kVanillaOrder) {
				vanilla->Skills.emplace_back(nullptr);
				vanilla->ActorValues.push_back(util::ParseSkill(name).value_or(RE::ActorValue::kHealth));
				vanilla->TreePerkPoints.push_back(nullptr);
			}
			vanilla->LastSelectedTree = 15;  // open on the vanilla tree the game would show first
			pages.push_back(vanilla);
		}

		// a page holds at most the 18 trees of the vanilla skydome; a longer group goes on over several pages
		// a_rank: position on the page, or -1 = not on this page. Equal ranks keep the file key order.
		const auto fill = [&](const std::string& a_name, auto&& a_rank) {
			std::vector<std::pair<std::ptrdiff_t, Tree*>> take;
			for (auto& t : trees) {
				if (t.used)
					continue;
				const std::ptrdiff_t rank = a_rank(t);
				if (rank >= 0)
					take.emplace_back(rank, &t);
			}
			std::ranges::stable_sort(take, {}, &std::pair<std::ptrdiff_t, Tree*>::first);

			std::shared_ptr<SkillGroup> page;
			std::uint32_t part = 1;
			for (const auto& [rank, t] : take) {
				if (!page || page->Skills.size() >= 18) {
					page = NewPage(part == 1 ? a_name : std::format("{} {}", a_name, part));
					++part;
					pages.push_back(page);
				}
				AddTree(*page, *t);
				t->used = true;
			}
		};

		// a group page lists its trees in the order of its line in SkillRing.ini
		for (const auto& g : settings.groups) {
			fill(g.name, [&](const Tree& t) -> std::ptrdiff_t {
				for (std::size_t i = 0; i < g.members.size(); ++i) {
					if (Matches({ g.members[i] }, { t.id, t.name, t.key }))
						return static_cast<std::ptrdiff_t>(i);
				}
				return -1;
			});
		}
		fill(settings.moreName, [](const Tree&) -> std::ptrdiff_t { return 0; });

		// two trees sit opposite each other (0 and 180 degrees). The game builds the camera from Point00 and the
		// camera right point; on one line through the centre that tips the dome on its side (Nexus report 29.12.).
		// Point02 then stays on its vanilla place (LayoutSkydome restores the unused points) and gives the plane.
		for (const auto& page : pages) {
			if (!page->OwnSkydome && page->Skills.size() == 2)
				page->CameraRightPoint = 2;
		}

		for (std::size_t p = 0; p < pages.size(); ++p) {
			const auto& page = pages[p];
			std::string names;
			for (const auto& sk : page->Skills) {
				if (sk) {
					names += names.empty() ? "" : ", ";
					names += sk->GetName();
				}
			}
			logger::info("Ring: page {} '{}' with {} trees{}{}"sv, p, page->PageName, page->Skills.size(), names.empty() ? "" : ": ", names);
		}
		logger::info("Ring: {} pages, {} custom trees, page keys {:X}/{:X} (pad {:X}/{:X})"sv,
			pages.size(), trees.size(), g_keys.prev, g_keys.next, g_keys.padPrev, g_keys.padNext);
		return pages;
	}
}

namespace CustomSkills::Ring
{
	namespace
	{
		struct Original
		{
			RE::NiPointer<RE::NiAVObject> node;
			RE::NiTransform local;
		};

		// original local transforms, keyed by node (the skydome model can be cached and reused)
		std::unordered_map<RE::NiAVObject*, Original> g_originals;
		// points past the 18 of the model. They hang under a vanilla point (tree i under Point(i-18)), never under
		// the points' own parent: that is a BSOrderedNode in the vanilla skydome and growing its child array at
		// runtime crashes (26.12., test copy). The vanilla points have no children; the game itself hangs the
		// perk trees under them, so their arrays are made for growing.
		std::vector<RE::NiPointer<RE::NiNode>> g_extraPoints;
		RE::NiAVObject* g_lastRoot = nullptr;
		std::uint32_t g_lastCount = 0;
		bool g_lastCustom = false;

		const RE::NiTransform& OriginalOf(RE::NiAVObject* a_node)
		{
			auto [it, inserted] = g_originals.try_emplace(a_node);
			if (inserted) {
				it->second.node.reset(a_node);
				it->second.local = a_node->local;
			}
			return it->second.local;
		}

		// turn clockwise around +Z (seen from above) by a_angle; the vanilla points run clockwise from +Y
		RE::NiMatrix3 TurnZ(float a_angle)
		{
			const float c = std::cos(a_angle);
			const float s = std::sin(a_angle);
			RE::NiMatrix3 m;
			m.entry[0][0] = c;    m.entry[0][1] = s;    m.entry[0][2] = 0.0f;
			m.entry[1][0] = -s;   m.entry[1][1] = c;    m.entry[1][2] = 0.0f;
			m.entry[2][0] = 0.0f; m.entry[2][1] = 0.0f; m.entry[2][2] = 1.0f;
			return m;
		}

		// NiNode::Create of the linked CommonLib hands out 0x110 bytes (seen 26.12.: nodes 0x110 apart), the engine
		// constructor writes 0x128 -> the next node overwrote the previous one's vtable. Allocate ourselves.
		RE::NiNode* NewNode()
		{
			constexpr std::size_t size = 0x130;  // NiNode is 0x128 on SE and AE
			static_assert(size >= 0x128);
			const auto mem = RE::malloc(size);
			if (!mem) {
				return nullptr;
			}
			std::memset(mem, 0, size);
			using ctor_t = RE::NiNode* (*)(void*, std::uint16_t);
			static REL::Relocation<ctor_t> ctor{ RELOCATION_ID(68936, 70287) };
			return ctor(mem, 0);
		}

		RE::NiAVObject* Find(RE::NiAVObject* a_root, const char* a_fmt, std::uint32_t a_index)
		{
			char name[32];
			std::snprintf(name, sizeof(name), a_fmt, a_index);
			return a_root->GetObjectByName(RE::BSFixedString(name));
		}
	}

	void LayoutSkydome(RE::NiAVObject* a_root, std::uint32_t a_count, bool a_customPage)
	{
		if (!a_root || a_count == 0 || (a_root == g_lastRoot && a_count == g_lastCount && a_customPage == g_lastCustom)) {
			return;
		}

		const auto point0 = Find(a_root, "Point%02u", 0);
		const auto parent = point0 ? point0->parent : nullptr;
		if (!parent) {
			logger::warn("Ring: skydome has no Point00, layout skipped"sv);
			g_lastRoot = a_root;
			g_lastCount = a_count;
			g_lastCustom = a_customPage;
			return;
		}

		constexpr float pi = 3.14159265358979f;
		constexpr float vanillaStep = 2.0f * pi / 18.0f;
		const float step = 2.0f * pi / static_cast<float>(a_count);

		const auto& p0 = OriginalOf(point0);
		// keep the vanilla distance between neighbouring trees: a ring of more than 18 trees gets a wider circle
		const float vanillaRadius = std::sqrt(p0.translate.x * p0.translate.x + p0.translate.y * p0.translate.y);
		const float radius = vanillaRadius * (std::max)(1.0f, static_cast<float>(a_count) / 18.0f);
		const float height = p0.translate.z;

		std::uint32_t created = 0;
		if (a_root != g_lastRoot) {
			g_extraPoints.clear();
		}
		for (std::uint32_t i = 0; i < a_count; ++i) {
			const float angle = step * static_cast<float>(i);
			// in the points' parent space. Every vanilla point is turned to its own angle (Point01 by 20 deg, ...):
			// the perk tree hung under it faces the ring centre through that turn, so a moved point turns along.
			RE::NiTransform wanted = OriginalOf(point0);
			wanted.rotate = TurnZ(angle) * wanted.rotate;
			wanted.translate = { radius * std::sin(angle), radius * std::cos(angle), height };

			if (i < 18) {
				const auto node = Find(a_root, "Point%02u", i);
				if (!node) {
					continue;  // a model without this vanilla point: leave the game's own handling
				}
				const auto& orig = OriginalOf(node);
				node->local.rotate = TurnZ(angle - vanillaStep * static_cast<float>(i)) * orig.rotate;
				node->local.scale = orig.scale;
				node->local.translate = wanted.translate;
				continue;
			}

			const std::uint32_t extra = i - 18;
			const auto host = Find(a_root, "Point%02u", extra % 18);
			const auto hostNode = host ? host->AsNode() : nullptr;
			if (!hostNode) {
				continue;
			}
			while (g_extraPoints.size() <= extra) {
				g_extraPoints.emplace_back(nullptr);
			}
			auto& slot = g_extraPoints[extra];
			if (!slot || slot->parent != hostNode) {
				RE::NiPointer<RE::NiNode> fresh(NewNode());
				char name[32];
				std::snprintf(name, sizeof(name), "Point%02u", i);
				fresh->name = name;
				// safety only: a child array with growth 0 could not take the new child (the vanilla points have 1)
				// NiNode::children at 0x110 (SE/AE): capacity +0x10, freeIdx +0x12, size +0x14, growBy +0x16
				const auto arr = reinterpret_cast<std::uint8_t*>(hostNode) + 0x110;
				auto& growBy = *reinterpret_cast<std::uint16_t*>(arr + 0x16);
				if (growBy == 0) {
					growBy = 4;
				}
				hostNode->AttachChild(fresh.get(), true);
				slot = fresh;
				++created;
			}
			// host was laid out above (its index is lower), so its local is final here
			slot->local = hostNode->local.Invert() * wanted;
		}

		// vanilla points this page does not use go back to their place in the model: a page before may have moved
		// them, and a page of two trees takes Point02 as camera right point
		for (std::uint32_t i = a_count; i < 18; ++i) {
			if (const auto node = Find(a_root, "Point%02u", i)) {
				node->local = OriginalOf(node);
			}
		}

		// constellation pictures: cImage i belongs to tree i (seen in game: index order puts each picture behind its
		// tree, an angle match does not). Each picture keeps exactly the place it has relative to its point in
		// the model: new = point_new * point_old^-1 * picture_old.
		// On a page of custom trees the vanilla pictures are hidden: they show the vanilla skills.
		std::uint32_t turned = 0;
		std::uint32_t hidden = 0;
		for (std::uint32_t i = 0; i < 18; ++i) {
			const auto image = Find(a_root, "cImage%02u", i);
			if (!image) {
				continue;
			}
			if (a_customPage) {
				image->GetFlags().set(RE::NiAVObject::Flag::kHidden);
				++hidden;
				continue;
			}
			image->GetFlags().reset(RE::NiAVObject::Flag::kHidden);
			const auto point = Find(a_root, "Point%02u", i);
			if (i >= a_count || !point || image->parent != point->parent) {
				continue;
			}
			const auto& orig = OriginalOf(image);
			const auto& pointOld = OriginalOf(point);
			image->local = point->local * (pointOld.Invert() * orig);
			++turned;
		}

		// no NiNode::Update here: the vanilla skydome carries transform controllers that must not run from inside
		// a menu callback. Only the moved nodes get their world transform, from their parent's current one.
		const auto refresh = [&](RE::NiAVObject* a_node) {
			if (a_node && a_node->parent) {
				a_node->world = a_node->parent->world * a_node->local;
			}
		};
		for (std::uint32_t i = 0; i < 18; ++i) {
			refresh(Find(a_root, "Point%02u", i));
		}
		for (auto& extraPoint : g_extraPoints) {
			refresh(extraPoint.get());
		}
		for (std::uint32_t i = 0; i < 18 && i < a_count; ++i) {
			refresh(Find(a_root, "cImage%02u", i));
		}

		logger::info("Ring: skydome laid out for {} trees (radius {:.1f}, {} points created, {} pictures turned, {} hidden)"sv,
			a_count, radius, created, turned, hidden);
		g_lastRoot = a_root;
		g_lastCount = a_count;
		g_lastCustom = a_customPage;
	}

	RE::NiNode* ExtraPoint(std::int32_t a_index)
	{
		if (a_index < 18) {
			return nullptr;
		}
		const auto extra = static_cast<std::size_t>(a_index - 18);
		if (extra >= g_extraPoints.size() || !g_extraPoints[extra] || !g_extraPoints[extra]->parent) {
			return nullptr;
		}
		const auto node = g_extraPoints[extra].get();
		node->world = node->parent->world * node->local;  // the host may have moved since the layout
		return node;
	}
}
