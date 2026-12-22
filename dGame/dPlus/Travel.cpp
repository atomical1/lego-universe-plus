#include "Travel.h"
#include "SaveSection.h"

#include <algorithm>
#include <charconv>
#include <limits>
#include <set>

namespace Plus {
	const std::vector<Route>& Routes() {
		// G, baseline 1.0. Edges are bidirectional. VE means the return instance.
		static const std::vector<Route> routes{
			{"NS", "PP"}, {"NS", "VG"}, {"NS", "TR"}, {"NS", "SP"}, {"NS", "S6"},
			{"NS", "AG"}, {"NS", "GF"}, {"NS", "FV"}, {"NS", "PC"}, {"NS", "NT"}, {"NS", "SB"}, {"NS", "CA"}, {"NS", "FB"},
			{"NS", "VE"},
			{"AG", "VG"}, {"AG", "TR"},
			{"GF", "PP"}, {"GF", "TR"},
			{"PC", "TR"},
			{"FV", "SP"},
			{"SB", "MB"}, {"SB", "DF"}, {"SB", "RC"}, {"SB", "PB"}, {"SB", "S6"},
			{"MB", "RC"},
			{"DF", "FB"},
			{"CA", "AG"}, {"CA", "GF"}, {"CA", "FV"}, {"CA", "NT"},
			{"NT", "CP"}, {"NT", "NJ"},
			{"NT", "KG"},
			{"PP", "CI"},
			{"RC", "CI"},
			{"VG", "KG"},
			{"SP", "KG"}, {"SP", "TR"},
			{"S6", "BM"},
			{"CP", "BM"},
			{"NJ", "FT"}, {"NJ", "EG"},
		};
		return routes;
	}

	namespace {
		bool Available(const Manifest& maps, const std::string& key) {
			const auto it = maps.find(key);
			return it != maps.end() && it->second.enabled;
		}

		bool Blank(const std::string& value) {
			return value.find_first_not_of(" \r\n\t") == std::string::npos;
		}
	}

	bool Valid(const Manifest& maps) {
		if (!Available(maps, "NS")) return false;
		std::set<unsigned> ids;
		for (const auto& [key, spot] : maps) {
			if (Blank(key)) return false;
			if (!spot.enabled) continue;
			// Reject truncation and the server's 16-bit invalid map sentinel.
			if (spot.map == 0 || spot.map >= std::numeric_limits<std::uint16_t>::max() ||
				Blank(spot.pad) || Blank(spot.fingerprint) || !ids.insert(spot.map).second) return false;
		}
		return true;
	}

	std::vector<std::string> Destinations(const Manifest& maps, const std::string& from, bool joined) {
		std::vector<std::string> choices;
		if (!joined || !Valid(maps) || !Available(maps, from)) return choices;
		for (const auto& edge : Routes()) {
			if (edge.from == from && Available(maps, edge.to)) choices.push_back(edge.to);
			if (edge.to == from && Available(maps, edge.from)) choices.push_back(edge.from);
		}
		return choices;
	}

	std::optional<Trip> Begin(const Manifest& maps, const std::string& from, const std::string& to,
		bool joined, std::uint64_t id) {
		const auto choices = Destinations(maps, from, joined);
		if (!id || std::find(choices.begin(), choices.end(), to) == choices.end()) return std::nullopt;
		return Trip{from, to, id, maps.at(from), maps.at(to)};
	}

	std::string Resolve(const Manifest& maps, std::optional<Trip>& pending, std::uint64_t id, bool arrived) {
		if (!pending || !id || pending->id != id || !Valid(maps)) return {};
		const auto& trip = *pending;
		std::string landing = "NS";
		if (arrived && Available(maps, trip.to) && maps.at(trip.to) == trip.destination) {
			landing = trip.to;
		} else if (Available(maps, trip.from) && maps.at(trip.from) == trip.origin) {
			landing = trip.from;
		}
		pending.reset();
		return landing;
	}

	namespace {
		void WriteLanding(tinyxml2::XMLElement* node, const std::string& key, const Landing& spot) {
			node->SetAttribute("key", key.c_str());
			node->SetAttribute("map", spot.map);
			node->SetAttribute("pad", spot.pad.c_str());
			node->SetAttribute("fingerprint", spot.fingerprint.c_str());
		}

		template<class T>
		bool ReadNumber(const char* value, T& out) {
			if (!value) return false;
			const auto end = value + std::char_traits<char>::length(value);
			const auto [ptr, error] = std::from_chars(value, end, out);
			return error == std::errc{} && ptr == end && out != 0;
		}

		bool ReadLanding(const tinyxml2::XMLElement* node, std::string& key, Landing& spot) {
			if (!node || node->NextSiblingElement(node->Name()) || !node->Attribute("key") ||
				!node->Attribute("pad") || !node->Attribute("fingerprint") ||
				!ReadNumber(node->Attribute("map"), spot.map)) return false;
			key = node->Attribute("key");
			spot.pad = node->Attribute("pad");
			spot.fingerprint = node->Attribute("fingerprint");
			spot.enabled = true;
			return !Blank(key) && !Blank(spot.pad) && !Blank(spot.fingerprint) && spot.map < 65535;
		}
	}

	bool StageTrip(tinyxml2::XMLDocument& doc, const Manifest& maps, const std::string& from,
		const std::string& to, bool joined, std::uint64_t id) {
		if (!Save::Compatible(doc)) return false;
		const auto trip = Begin(maps, from, to, joined, id);
		if (!trip) return false;
		auto* plus = Save::Section(doc);
		if (plus->FirstChildElement("trip")) return false;
		auto* node = plus->InsertNewChildElement("trip");
		node->SetAttribute("id", id);
		WriteLanding(node->InsertNewChildElement("origin"), from, trip->origin);
		WriteLanding(node->InsertNewChildElement("destination"), to, trip->destination);
		return true;
	}

	std::string ResolveTrip(tinyxml2::XMLDocument& doc, const Manifest& maps, std::uint64_t id, bool arrived) {
		if (!Save::Compatible(doc)) return {};
		auto* plus = doc.RootElement()->FirstChildElement("plus");
		auto* node = plus ? plus->FirstChildElement("trip") : nullptr;
		Trip trip{};
		if (!node || node->NextSiblingElement("trip") || !ReadNumber(node->Attribute("id"), trip.id) ||
			trip.id != id || !ReadLanding(node->FirstChildElement("origin"), trip.from, trip.origin) ||
			!ReadLanding(node->FirstChildElement("destination"), trip.to, trip.destination)) return {};
		const auto& edges = Routes();
		if (std::none_of(edges.begin(), edges.end(), [&](const Route& edge) {
			return (edge.from == trip.from && edge.to == trip.to) || (edge.from == trip.to && edge.to == trip.from);
		})) return {};
		std::optional<Trip> pending = trip;
		auto landing = Resolve(maps, pending, id, arrived);
		if (!landing.empty()) plus->DeleteChild(node);
		return landing;
	}
}
