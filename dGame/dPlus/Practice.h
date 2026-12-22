#pragma once

#include "Combat.h"
#include "SaveSection.h"
#include <algorithm>
#include <optional>

namespace Plus {
	// This adapter only receives server-confirmed eligibility and encounter contacts.
	// Never read these fields from a client request.
	struct Eligibility {
		int level;
		bool matchingRankThree; // includes a room-only loan
		bool solo;
		bool ownFaction;
	};

	inline const char* KitKey(Kit kit) { return kit == Kit::Knight ? "knight" : "engineer"; }
	inline constexpr const char* SlotNames[]{"s1", "s2", "s3", "s4", "s5", "s6"};

	inline std::optional<Cooldowns> ReadTimers(const tinyxml2::XMLDocument& doc, Kit kit) {
		if (!Save::Compatible(doc)) return {};
		Cooldowns saved;
		const auto* plus = doc.RootElement()->FirstChildElement("plus");
		const auto* entry = plus ? plus->FirstChildElement(KitKey(kit)) : nullptr;
		if (!entry) return saved;
		if (entry->NextSiblingElement(KitKey(kit))) return {};
		const auto read = [&](const char* key, Time& value) {
			return entry->QueryInt64Attribute(key, &value) == tinyxml2::XML_SUCCESS && value >= 0;
		};
		if (!read("combo", saved.combo) || !read("pickup", saved.pickup)) return {};
		for (int i = 0; i < 6; ++i) if (!read(SlotNames[i], saved.until[i])) return {};
		return saved;
	}

	class Attempt {
	public:
		// 'now' and all subsequent times use the same absolute server clock.
		static std::optional<Attempt> Start(const tinyxml2::XMLDocument& doc, Kit kit,
			Eligibility eligibility, Time now, int energy) {
			if (now < 0 || energy < 1 || eligibility.level < 30 || !eligibility.matchingRankThree ||
				!eligibility.solo || !eligibility.ownFaction) return {};
			const auto timers = ReadTimers(doc, kit);
			if (!timers) return {};
			const auto* plus = doc.RootElement()->FirstChildElement("plus");
			const auto* rewards = plus ? plus->FirstChildElement("rewards") : nullptr;
			if (!rewards || !rewards->BoolAttribute("slot5") || rewards->NextSiblingElement("rewards")) return {};
			return Attempt(doc, kit, now, energy, *timers);
		}

		bool Cast(int slot, Time now, Target target = {}) {
			if (!Active(now) || !fighter.Cast(slot, now, target)) return false;
			if (kit == Kit::Engineer && slot == 4 && slowed) repacked = true;
			return true;
		}

		bool Warning(Time now) const {
			if (kit != Kit::Knight || failed || passed || now < start || passes >= 3) return false;
			const auto delta = now - start;
			const auto impact = 4000 + passes * 10000;
			return delta >= impact - 2000 && delta < impact;
		}

		// Called by the authoritative charge simulation. Missed passes fail the attempt.
		bool Charge(Time now, bool frontal, bool wallInPath) {
			if (kit != Kit::Knight || !Active(now)) return false;
			const auto due = 4000 + passes * 10000;
			if (now - start < due) return false;
			if (now - start >= due + 10000 ||
				!(passes < 2 ? fighter.Block(now, frontal) : wallInPath && fighter.Cover(now))) {
				failed = true;
				return false;
			}
			passed = ++passes == 3;
			return true;
		}

		bool CourierCrossed(Time now) {
			if (kit != Kit::Engineer || !Active(now) || !fighter.RelayActive(now)) return false;
			slowed = true;
			return true;
		}

		bool BridgeCompleted(Time now) {
			if (kit != Kit::Engineer || !Active(now) || !repacked) return false;
			passed = true;
			return true;
		}

		// Only timers and one per-kit entitlement go into the character save.
		// The owner must commit that snapshot before the game acknowledges success.
		bool Stage(tinyxml2::XMLDocument& doc) const {
			if (owner != &doc) return false;
			const auto current = ReadTimers(doc, kit);
			if (!current) return false;
			auto* plus = doc.RootElement()->FirstChildElement("plus");
			auto* rewards = plus ? plus->FirstChildElement("rewards") : nullptr;
			if (!rewards || !rewards->BoolAttribute("slot5")) return false;
			auto* entry = plus->FirstChildElement(KitKey(kit));
			if (!entry) entry = plus->InsertNewChildElement(KitKey(kit));
			const auto& times = fighter.Timers();
			for (int i = 0; i < 6; ++i)
				entry->SetAttribute(SlotNames[i], std::max(current->until[i], times.until[i]));
			entry->SetAttribute("combo", std::max(current->combo, times.combo));
			entry->SetAttribute("pickup", std::max(current->pickup, times.pickup));
			if (passed) entry->SetAttribute("mastered", true);
			return true;
		}
		bool Passed() const { return passed; }

	private:
		Attempt(const tinyxml2::XMLDocument& doc, Kit type, Time now, int energy, Cooldowns timers) :
			owner(&doc), kit(type), start(now), last(now), fighter(type, energy, 5, timers) {}
		bool Active(Time now) {
			if (failed || passed || now < last) return false;
			last = now;
			if (now - start >= 45000) failed = true;
			return !failed;
		}
		const tinyxml2::XMLDocument* owner;
		Kit kit;
		Time start, last;
		Fighter fighter;
		int passes = 0;
		bool failed = false, passed = false, slowed = false, repacked = false;
	};
}
