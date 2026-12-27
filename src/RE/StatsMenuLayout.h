#pragma once

// Byte offsets of StatsMenu fields as used by the game code we patch.
// Same on SE 1.5.97 and AE 1.6/1.7 (checked in the disassembly of both).
namespace RE::StatsMenuLayout
{
	inline constexpr std::size_t kRuntimeData = 0x40;
	inline constexpr std::size_t kSelectedTree = kRuntimeData + offsetof(RE::StatsMenu::RUNTIME_DATA, selectedTree);
	inline constexpr std::size_t kNumSelectableTrees = kRuntimeData + offsetof(RE::StatsMenu::RUNTIME_DATA, numSelectableTrees);
	static_assert(kSelectedTree == 0x1C0);
	static_assert(kNumSelectableTrees == 0x310);
}
