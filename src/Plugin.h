#pragma once

namespace Plugin
{
	inline constexpr auto NAME = "SkillRing"sv;
	inline constexpr REL::Version VERSION{ 0, 2, 0, 0 };

	// false if the hook sites did not match or the Custom Skills Framework is installed too
	inline bool g_hooksActive = false;
}
