#include "Travel.h"
#include "Checkpoints.h"
#include "tinyxml2.h"

#include <algorithm>
#include <set>
#include <cstdlib>
#include <iostream>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace {

using namespace Plus;

[[noreturn]] void Fail(std::string_view message) {
    std::cerr << "TravelTests: " << message << '\n';
    std::exit(EXIT_FAILURE);
}

void Require(bool condition, std::string_view message) {
    if (!condition) Fail(message);
}

Landing FakeLanding(unsigned map) {
    return Landing{map, "test-pad", "synthetic-fingerprint", true};
}

Manifest FakeManifest() {
    Manifest manifest;
    unsigned map = 1;
    for (const auto& route : Routes()) {
        if (!manifest.contains(route.from)) manifest.emplace(route.from, FakeLanding(map++));
        if (!manifest.contains(route.to)) manifest.emplace(route.to, FakeLanding(map++));
    }
    return manifest;
}

void TestEdge(const Manifest& manifest, const Route& route, bool joined,
              unsigned long long& id) {
    auto destinations = Destinations(manifest, route.from, joined);
    Require(std::find(destinations.begin(), destinations.end(), route.to) != destinations.end(),
            "route destination missing from source choices");
    auto trip = Begin(manifest, route.from, route.to, joined, id);
    Require(trip.has_value(), "valid route was not accepted");
    Require(trip->from == route.from && trip->to == route.to && trip->id == id,
            "accepted trip fields do not match request");
    std::optional<Trip> pending = trip;
    Require(Resolve(manifest, pending, id, true) == route.to,
            "successful arrival did not resolve to destination");
    Require(!pending.has_value(), "successful resolution did not consume request");
    ++id;
}

} // namespace

int main() {
    Manifest manifest = FakeManifest();
    Require(manifest.size() == 26 && Routes().size() == 43, "G coverage changed");
    Require(Valid(manifest), "synthetic route manifest should be valid");

    unsigned long long id = 1;
    std::set<std::pair<std::string, std::string>> edges;
    for (const auto& route : Routes()) {
        Require(route.from != route.to && edges.insert(std::minmax(route.from, route.to)).second,
                "self-loop or duplicate route");
        TestEdge(manifest, route, true, id);
        TestEdge(manifest, Route{route.to, route.from}, true, id);
    }

    Manifest duplicateMaps = manifest;
    if (duplicateMaps.size() >= 2) {
        auto first = duplicateMaps.begin();
        auto second = std::next(first);
        second->second.map = first->second.map;
        Require(!Valid(duplicateMaps), "duplicate map IDs should invalidate manifest");
    }

    Manifest emptyPad = manifest;
    emptyPad.begin()->second.pad.clear();
    Require(!Valid(emptyPad), "empty pad should invalidate manifest");

    for (const auto& route : Routes()) {
        const auto choices = Destinations(manifest, route.from, false);
        Require(choices.empty() && !Begin(manifest, route.from, route.to, false, id),
                "Plus travel requires faction membership");
    }

    Manifest noPp = manifest;
    noPp.erase("PP");
    Require(!Begin(noPp, "NS", "PP", true, id).has_value(),
            "NS to missing PP should be denied");
    noPp = manifest;
    noPp.at("PP").enabled = false;
    const auto choices = Destinations(noPp, "NS", true);
    Require(std::find(choices.begin(), choices.end(), "PP") == choices.end() &&
            !Begin(noPp, "NS", "PP", true, id), "disabled PP listed or allowed");
    Require(!Begin(manifest, "NS", "CI", true, id), "direct unlisted route");
    Require(!Begin(manifest, "NS", "PP", true, 0), "reserved trip id");
    auto broken = manifest;
    broken.at("PP").fingerprint.clear();
    Require(!Valid(broken), "missing fingerprint");
    broken = manifest;
    broken.at("PP").map = 65535;
    Require(!Valid(broken), "reserved map identifier");

    auto validTrip = Begin(manifest, "NS", "PP", true, id);
    Require(validTrip.has_value(), "missing direct route");
    {
        std::optional<Trip> pending = validTrip;
        Require(Resolve(manifest, pending, id + 1, true).empty(),
                "stale response should be ignored");
        Require(pending.has_value(), "stale response changed pending request");
        Require(Resolve(manifest, pending, id, true) == "PP",
                "valid response after stale response should succeed");
        Require(Resolve(manifest, pending, id, true).empty(),
                "duplicate response should be ignored");
    }

    auto inFlight = Begin(manifest, "GF", "PP", true, id + 10);
    Require(inFlight.has_value(), "missing ferry");
    {
        std::optional<Trip> pending = inFlight;
        Manifest destinationGone = manifest;
        destinationGone.erase("PP");
        Require(Resolve(destinationGone, pending, id + 10, true) == "GF",
                "removed destination should fall back to origin");

        pending = inFlight;
        Require(Resolve(manifest, pending, id + 10, false) == "GF", "interrupted ferry");
        pending = inFlight;
        destinationGone = manifest;
        destinationGone.at("PP").fingerprint = "replaced";
        Require(Resolve(destinationGone, pending, id + 10, true) == "GF", "changed destination");
        pending = inFlight;
        Manifest originGone = manifest;
        originGone.erase("GF");
        Require(Resolve(originGone, pending, id + 10, false) == "NS",
                "missing origin fallback should resolve to NS");
        pending = inFlight;
        originGone.erase("NS");
        Require(Resolve(originGone, pending, id + 10, false).empty() && pending,
                "do not discard recovery data without a safe fallback");
    }

    tinyxml2::XMLDocument source;
    Require(source.Parse("<obj><char ls='7510'/></obj>") == tinyxml2::XML_SUCCESS, "test input");
    Require(Apply(source, Event::BraceTurnout, true) == Result::Saved, "cargo checkpoint");
    Require(StageTrip(source, manifest, "GF", "PP", true, 81), "stage trip");
    Require(!StageTrip(source, manifest, "GF", "TR", true, 82), "overwrote pending trip");
    tinyxml2::XMLPrinter xml(nullptr, true);
    source.Print(&xml);
    tinyxml2::XMLDocument restored;
    Require(restored.Parse(xml.CStr()) == tinyxml2::XML_SUCCESS, "reconnect");
    Require(ResolveTrip(restored, manifest, 82, true).empty(), "stale response");
    Require(ResolveTrip(restored, noPp, 81, true) == "GF", "unsafe reloaded arrival");
    Require(ResolveTrip(restored, manifest, 81, true).empty(), "resolved twice");
    Require(ReadFreight(restored) == Freight::Braced, "travel reset freight");
    Require(restored.RootElement()->FirstChildElement("char")->IntAttribute("ls") == 7510,
            "trip changed native score");
    Require(StageTrip(restored, manifest, "GF", "PP", true, 83), "second trip");
    Require(ResolveTrip(restored, manifest, 83, true) == "PP", "normal arrival");
    Require(StageTrip(restored, manifest, "PP", "GF", true, 84), "return trip");
    auto* trip = restored.RootElement()->FirstChildElement("plus")->FirstChildElement("trip");
    trip->SetAttribute("id", "84x");
    Require(ResolveTrip(restored, manifest, 84, true).empty(), "invalid ID accepted");
    return EXIT_SUCCESS;
}
