#pragma once

#include <RE/Skyrim.h>
#include <SKSE/SKSE.h>

#ifdef NDEBUG
#include <spdlog/sinks/basic_file_sink.h>
#else
#include <spdlog/sinks/msvc_sink.h>
#endif

using namespace std::literals;

namespace logger = SKSE::log;

namespace util
{
	using SKSE::stl::report_and_fail;
	using std::to_underlying;

	template <std::size_t N>
	[[nodiscard]] inline consteval std::array<std::uint8_t, N> jit_buffer()
	{
		return []<std::size_t... I>(std::index_sequence<I...>)
		{
			return std::array<std::uint8_t, N>{ { (static_cast<void>(I), REL::INT3)... } };
		}(std::make_index_sequence<N>());
	}

	template <typename T>
	inline void write_disp(std::uintptr_t a_dst, std::uintptr_t a_rip, REL::Relocation<T*>& a_var)
	{
		const auto disp = reinterpret_cast<const std::byte*>(a_var.get()) -
			reinterpret_cast<const std::byte*>(a_rip);

		REL::safe_write(a_dst, static_cast<std::int32_t>(disp));
	}

	inline void write_14branch(std::uintptr_t a_src, const void* a_code)
	{
#pragma pack(push, 1)
		struct Assembly
		{
			// jmp [rip]
			std::uint8_t jmp;    // 0 - 0xFF
			std::uint8_t modrm;  // 1 - 0x25
			std::int32_t disp;   // 2 - 0x00000000
			std::uint64_t addr;  // 6 - [rip]
		};
		static_assert(offsetof(Assembly, jmp) == 0x0);
		static_assert(offsetof(Assembly, modrm) == 0x1);
		static_assert(offsetof(Assembly, disp) == 0x2);
		static_assert(offsetof(Assembly, addr) == 0x6);
		static_assert(sizeof(Assembly) == 0xE);
#pragma pack(pop)

		Assembly mem{
			.jmp = 0xFF,
			.modrm = 0x25,
			.disp = 0x00000000,
			.addr = std::bit_cast<std::uint64_t>(a_code),
		};

		REL::safe_write(a_src, std::addressof(mem), sizeof(mem));
	}

	[[nodiscard]] constexpr int ascii_tolower(int ch) noexcept
	{
		if (ch >= 'A' && ch <= 'Z')
			ch += 'a' - 'A';
		return ch;
	}

	struct iless
	{
		using is_transparent = int;

		template <std::ranges::contiguous_range S1, std::ranges::contiguous_range S2>
			requires(
				std::is_same_v<std::ranges::range_value_t<S1>, char> &&
				std::is_same_v<std::ranges::range_value_t<S2>, char>)
		constexpr bool operator()(S1&& a_str1, S2&& a_str2) const
		{
			std::size_t count = std::ranges::size(a_str2);
			const std::size_t len1 = std::ranges::size(a_str1);
			const bool shorter = len1 < count;
			if (shorter)
				count = len1;

			if (count) {
				const char* p1 = std::ranges::data(a_str1);
				const char* p2 = std::ranges::data(a_str2);

				do {
					const int ch1 = ascii_tolower(*p1++);
					const int ch2 = ascii_tolower(*p2++);
					if (ch1 != ch2)
						return ch1 < ch2;
				} while (--count);
			}

			return shorter;
		}
	};

	template <typename T, typename Allocator = std::allocator<std::pair<const std::string, T>>>
	using istring_map = std::map<std::string, T, iless, Allocator>;

	inline std::optional<RE::ActorValue> ParseSkill(std::string_view a_name)
	{
		static constexpr auto SKILLS = std::to_array<std::pair<std::string_view, RE::ActorValue>>({
			{ "Alchemy"sv, RE::ActorValue::kAlchemy },
			{ "Alteration"sv, RE::ActorValue::kAlteration },
			{ "Block"sv, RE::ActorValue::kBlock },
			{ "Conjuration"sv, RE::ActorValue::kConjuration },
			{ "Destruction"sv, RE::ActorValue::kDestruction },
			{ "Enchanting"sv, RE::ActorValue::kEnchanting },
			{ "HeavyArmor"sv, RE::ActorValue::kHeavyArmor },
			{ "Illusion"sv, RE::ActorValue::kIllusion },
			{ "LightArmor"sv, RE::ActorValue::kLightArmor },
			{ "Lockpicking"sv, RE::ActorValue::kLockpicking },
			{ "Marksman"sv, RE::ActorValue::kArchery },
			{ "OneHanded"sv, RE::ActorValue::kOneHanded },
			{ "Pickpocket"sv, RE::ActorValue::kPickpocket },
			{ "Restoration"sv, RE::ActorValue::kRestoration },
			{ "Smithing"sv, RE::ActorValue::kSmithing },
			{ "Sneak"sv, RE::ActorValue::kSneak },
			{ "Speechcraft"sv, RE::ActorValue::kSpeech },
			{ "TwoHanded"sv, RE::ActorValue::kTwoHanded },
			{ "VampirePerks"sv, RE::ActorValue::kVampirePerks },
			{ "WerewolfPerks"sv, RE::ActorValue::kWerewolfPerks },
		});
		static_assert(std::ranges::is_sorted(SKILLS));

		const auto it = std::ranges::lower_bound(
			SKILLS,
			a_name,
			iless{},
			[](auto&& kv)
			{
				return kv.first;
			});

		if (it != std::end(SKILLS) && !iless{}(a_name, it->first)) {
			return it->second;
		}

		return std::nullopt;
	}

}

namespace util
{
	template <std::size_t N>
	struct fixed_string
	{
		char value[N]{};
		consteval fixed_string(const char (&a_str)[N]) { std::copy_n(a_str, N, value); }
	};

	// Replacement for the "_gs" game setting literal of the Exit-9B CommonLibSSE fork.
	// The value type follows the Bethesda prefix (s = string, i = int, u = uint, f = float, b = bool).
	// Looks the setting up on every access, so it never caches a stale pointer.
	template <fixed_string S>
	struct GameSettingRef
	{
		static constexpr char prefix = S.value[0];
		using value_type = std::conditional_t<prefix == 's', const char*,
			std::conditional_t<prefix == 'i', std::int32_t,
			std::conditional_t<prefix == 'u', std::uint32_t,
			std::conditional_t<prefix == 'f', float, bool>>>>;

		[[nodiscard]] static RE::Setting* get()
		{
			auto* const collection = RE::GameSettingCollection::GetSingleton();
			return collection ? collection->GetSetting(S.value) : nullptr;
		}

		[[nodiscard]] explicit operator bool() const { return get() != nullptr; }

		[[nodiscard]] value_type operator*() const
		{
			auto* const setting = get();
			if constexpr (prefix == 's') return setting->GetString();
			else if constexpr (prefix == 'i') return setting->data.i;
			else if constexpr (prefix == 'u') return setting->data.u;
			else if constexpr (prefix == 'f') return setting->GetFloat();
			else return setting->GetBool();
		}

		[[nodiscard]] value_type value_or(value_type a_default) const
		{
			return get() ? **this : a_default;
		}
	};
}

template <util::fixed_string S>
[[nodiscard]] inline util::GameSettingRef<S> operator""_gs()
{
	return {};
}

namespace util
{
	// Makes a code buffer in our own .jit section writable while a patch is
	// generated into it, then restores the protection (replacement for
	// REL::safe_write_context of the Exit-9B CommonLibSSE fork).
	class write_context
	{
	public:
		write_context(void* a_address, std::size_t a_size) :
			_address(a_address), _size(a_size)
		{
			_ok = REX::W32::VirtualProtect(_address, _size, 0x40 /* PAGE_EXECUTE_READWRITE */, std::addressof(_old));
		}
		~write_context()
		{
			if (_ok) {
				std::uint32_t tmp{};
				REX::W32::VirtualProtect(_address, _size, _old, std::addressof(tmp));
				REX::W32::FlushInstructionCache(REX::W32::GetCurrentProcess(), _address, _size);
			}
		}
		write_context(const write_context&) = delete;
		write_context& operator=(const write_context&) = delete;
		explicit operator bool() const noexcept { return _ok; }

	private:
		void* _address;
		std::size_t _size;
		std::uint32_t _old{};
		bool _ok{ false };
	};
}

// differences between the CommonLibSSE-NG of the SE/AE build and alandtse's for 1.7
namespace compat
{
#ifdef SR_BUILD17
	using HUDType = RE::HUD_MESSAGE_TYPE;
#else
	using HUDType = RE::HUDData::Type;
#endif

	inline RE::StatsMenu::RUNTIME_DATA& StatsData(RE::StatsMenu* a_menu)
	{
#ifdef SR_BUILD17
		return *a_menu->GetRuntimeData();
#else
		return a_menu->GetRuntimeData();
#endif
	}

	inline const RE::StatsMenu::RUNTIME_DATA& StatsData(const RE::StatsMenu* a_menu)
	{
		return StatsData(const_cast<RE::StatsMenu*>(a_menu));
	}
}

#define DLLEXPORT __declspec(dllexport)

#include "Plugin.h"
