#include "Sites.h"

namespace Sites
{
	bool IsAE17()
	{
		return REL::Module::IsAE() && REL::Module::get().version() >= REL::Version(1, 7, 99, 0);
	}

	static std::size_t OffsetFor(const Site& a_site)
	{
		if (REL::Module::IsAE()) {
			return IsAE17() && a_site.ae17 != kNone ? a_site.ae17 : a_site.ae;
		}
		return a_site.se;
	}

	bool Used(const Site& a_site)
	{
		return OffsetFor(a_site) != kNone;
	}

	std::uintptr_t Address(const Site& a_site)
	{
		const auto offset = OffsetFor(a_site);
		if (offset == kNone) {
			return 0;
		}
		const auto base = a_site.id.address();
		return base ? base + offset : 0;
	}

	bool MatchPattern(std::uintptr_t a_address, std::string_view a_pattern)
	{
		const auto* bytes = reinterpret_cast<const std::uint8_t*>(a_address);
		std::size_t i = 0;
		std::size_t pos = 0;
		while (pos < a_pattern.size()) {
			while (pos < a_pattern.size() && a_pattern[pos] == ' ') {
				++pos;
			}
			if (pos + 2 > a_pattern.size()) {
				break;
			}
			const auto token = a_pattern.substr(pos, 2);
			pos += 2;
			if (token != "??") {
				std::uint8_t value = 0;
				const auto [ptr, ec] = std::from_chars(token.data(), token.data() + 2, value, 16);
				if (ec != std::errc{} || bytes[i] != value) {
					return false;
				}
			}
			++i;
		}
		return true;
	}

	bool VerifyAll()
	{
		const auto version = REL::Module::get().version();
		logger::info("Checking {} hook sites for Skyrim {} ({})"sv,
			std::size(ALL), version.string(), REL::Module::IsAE() ? (IsAE17() ? "AE 1.7" : "AE") : "SE");

		bool ok = true;
		for (const auto* site : ALL) {
			if (!Used(*site)) {
				logger::info("  {:45} not used on this version"sv, site->name);
				continue;
			}
			const auto address = Address(*site);
			if (!address) {
				logger::error("  {:45} address unknown"sv, site->name);
				ok = false;
				continue;
			}
			const std::string_view pattern = REL::Module::IsAE() ? site->patternAE : site->patternSE;
			if (!pattern.empty() && !MatchPattern(address, pattern)) {
				const auto* b = reinterpret_cast<const std::uint8_t*>(address);
				logger::error("  {:45} MISMATCH at +{:X}: {:02X} {:02X} {:02X} {:02X} {:02X} {:02X} {:02X} {:02X}, expected {}"sv,
					site->name, address - REL::Module::get().base(), b[0], b[1], b[2], b[3], b[4], b[5], b[6], b[7], pattern);
				ok = false;
				continue;
			}
			logger::info("  {:45} ok"sv, site->name);
		}
		return ok;
	}
}
