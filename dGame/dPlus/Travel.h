#pragma once

#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace tinyxml2 { class XMLDocument; }

namespace Plus {
	struct Route { std::string from, to; };
	struct Landing {
		unsigned map;
		std::string pad, fingerprint;
		bool enabled;
		bool operator==(const Landing&) const = default;
	};
	using Manifest = std::map<std::string, Landing>;
	struct Trip {
		std::string from, to;
		std::uint64_t id;
		Landing origin, destination;
	};

	const std::vector<Route>& Routes();
	bool Valid(const Manifest& maps);
	std::vector<std::string> Destinations(const Manifest& maps, const std::string& from, bool joined);
	std::optional<Trip> Begin(const Manifest& maps, const std::string& from, const std::string& to,
		bool joined, std::uint64_t id);
	// Empty means no safe action. Keep the pending record if recovery is blocked.
	std::string Resolve(const Manifest& maps, std::optional<Trip>& pending, std::uint64_t id, bool arrived);

	// The host must commit the character snapshot before sending a transfer.
	bool StageTrip(tinyxml2::XMLDocument& doc, const Manifest& maps, const std::string& from,
		const std::string& to, bool joined, std::uint64_t id);
	std::string ResolveTrip(tinyxml2::XMLDocument& doc, const Manifest& maps, std::uint64_t id, bool arrived);
}
