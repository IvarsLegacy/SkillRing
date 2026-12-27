#pragma once

#include <xbyak/xbyak.h>

namespace util
{
	// Replaces a_len bytes of game code at a_hook with a jump to a copy of a_code
	// in the SKSE trampoline. a_code must jump back by itself (usually to
	// a_hook + a_len). All labels used by a_code must be inside a_code, so the
	// copy stays valid. Used where the replaced block has a different length on
	// SE and AE: the same patch then works on every game version.
	inline void WriteDetour(std::uintptr_t a_hook, std::size_t a_len, Xbyak::CodeGenerator& a_code)
	{
		assert(a_len >= 5);
		a_code.ready();
		auto& trampoline = SKSE::GetTrampoline();
		void* const mem = trampoline.allocate(a_code.getSize());
		std::memcpy(mem, a_code.getCode(), a_code.getSize());
		REL::safe_fill(a_hook, REL::NOP, a_len);
		trampoline.write_branch<5>(a_hook, reinterpret_cast<std::uintptr_t>(mem));
	}
}
