#include "Combat.h"
#include <algorithm>
#include <cmath>
#include <limits>

namespace Plus {
	namespace {
		struct Action { int cost; Time cooldown; };
		constexpr Action Knight[]{{2,8000}, {3,10000}, {2,18000}, {0,7000}, {3,15000}, {0,12000}};
		constexpr Action Engineer[]{{2,7000}, {1,8000}, {3,12000}, {0,5000}, {1,10000}, {2,14000}};
		bool ValidTime(Time now) { return now >= 0 && now <= std::numeric_limits<Time>::max() - 20000; }
	}

	int Damage::Add(Time now, int hundredths) {
		if (!ValidTime(now) || hundredths <= 0) return 0;
		if (now >= expiry) remainder = 0;
		if (!remainder) expiry = now + 4000;
		const auto total = static_cast<Time>(remainder) + hundredths;
		remainder = static_cast<int>(total % 100);
		return static_cast<int>(total / 100);
	}

	Fighter::Fighter(Kit type, int cap, int trained, Cooldowns saved) :
		kit(type), maximum(std::max(0, cap)), energy(maximum), slots(std::clamp(trained, 0, 6)), cooldowns(saved) {}

	bool Fighter::Cast(int slot, Time now, Target t) {
		effect = {};
		if (!ValidTime(now) || slot < 1 || slot > slots || !t.valid || !std::isfinite(t.distance) ||
			t.distance < 0 || now < cooldowns.until[slot - 1]) return false;
		const auto action = (kit == Kit::Knight ? Knight : Engineer)[slot - 1];
		if (energy < action.cost) return false;

		if (kit == Kit::Knight) {
			switch (slot) {
			case 1:
				effect.dashMeters = t.hit ? std::min(6.0, t.distance) : 6.0;
				if (t.hit && t.distance <= 6) effect.staggerMs = t.boss ? (t.opening ? 500 : 0) : 1000;
				break;
			case 2:
				if (t.hit && t.distance <= 3) { effect.hits = 2; effect.hundredthsPerHit = 75; }
				break;
			case 3:
				shield = now + 6000;
				effect.shield = shieldLeft = 3;
				break;
			case 4:
				brace = now + 600;
				break;
			case 5:
				wall = now + 8000;
				wallHits = 3;
				break;
			case 6:
				if (!wallHits || now >= wall) return false;
				wallHits = 0;
				effect.armorRestore = 2;
				break;
			}
		} else {
			auto& selected = towers[t.fortified ? 1 : 0];
			switch (slot) {
			case 1:
			case 3:
				relay = 0;
				towers[slot == 3 ? 1 : 0] = {now, now + 12000, now + 1000, 0, slot == 3 ? 2 : 0};
				break;
			case 2:
				if (t.distance > 8) return false;
				if (t.hit && !t.boss) effect.suspendMs = 2000;
				if (t.hit && t.boss && t.opening) effect.staggerMs = 500;
				break;
			case 4:
				if (!selected.Live(now) || now - selected.built <= 1000) return false;
				selected = {};
				relay = 0;
				if (energy < maximum) ++energy;
				break;
			case 5:
				if (!towers[0].Live(now) || !towers[1].Live(now) || t.distance > 8) return false;
				relay = now + 5000;
				break;
			case 6:
				if (!selected.Live(now)) return false;
				selected.boostEnd = now + 4000;
				selected.nextShot = now + 500;
				break;
			}
		}
		energy -= action.cost;
		cooldowns.until[slot - 1] = now + action.cooldown;
		return true;
	}

	bool Fighter::Block(Time now, bool frontal) {
		effect = {};
		if (!frontal || now < 0 || now >= brace) return false;
		brace = 0;
		effect.hits = 1;
		effect.hundredthsPerHit = 150;
		return true;
	}

	bool Fighter::Cover(Time now) {
		if (now < 0) return false;
		if (kit == Kit::Knight) {
			if (now >= wall || !wallHits) return false;
			--wallHits;
		} else {
			auto& tower = towers[1];
			if (!tower.Live(now) || !tower.cover) return false;
			if (!--tower.cover) { tower = {}; relay = 0; }
		}
		return true;
	}

	bool Fighter::RelayActive(Time now) const {
		return now < relay && towers[0].Live(now) && towers[1].Live(now);
	}

	int Fighter::Absorb(Time now, int incoming) {
		if (now < 0 || now >= shield || incoming <= 0) return incoming;
		const int used = std::min(shieldLeft, incoming);
		shieldLeft -= used;
		return incoming - used;
	}

	int Fighter::Shots(Time now, bool fortified) {
		auto& t = towers[fortified ? 1 : 0];
		if (!t.Live(now)) return 0;
		int hits = 0;
		while (t.nextShot <= now && t.nextShot < t.expires) {
			++hits;
			if (t.nextShot < t.boostEnd) t.nextShot += 500;
			else if (t.nextShot == t.boostEnd) t.nextShot += 4000; // three seconds cooling, one to fire
			else t.nextShot += 1000;
		}
		effect = {hits, fortified ? 25 : 35};
		return hits;
	}

	bool Fighter::Recover(Time now, bool pickup, bool eligible) {
		auto& next = pickup ? cooldowns.pickup : cooldowns.combo;
		if (!ValidTime(now) || !eligible || energy >= maximum || now < next) return false;
		energy += std::min(maximum - energy, pickup ? 3 : 1);
		next = now + (pickup ? 8000 : 3000);
		return true;
	}

	void Fighter::ResetRoom() {
		brace = wall = shield = relay = 0;
		wallHits = shieldLeft = 0;
		towers[0] = towers[1] = {};
		effect = {};
	}
}
