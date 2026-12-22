#pragma once
#include <array>
#include <cstdint>

namespace Plus {
	using Time = std::int64_t; // server time in milliseconds
	enum class Kit { Knight, Engineer };
	struct Target {
		bool valid = true; // server-verified path, floor, ownership and prerequisites
		bool hit = true;
		bool fortified = false;
		double distance = 2;
		bool boss = false;
		bool opening = false;
	};
	struct Effect {
		int hits = 0;
		int hundredthsPerHit = 0;
		int staggerMs = 0;
		int suspendMs = 0;
		int armorRestore = 0;
		double dashMeters = 0;
		int shield = 0;
	};
	struct Cooldowns {
		std::array<Time, 6> until{};
		Time combo = 0, pickup = 0;
	};
	// One accumulator per source/target pair. Expire a partial hit after four seconds.
	struct Damage {
		int remainder = 0;
		Time expiry = 0;
		int Add(Time now, int hundredths);
	};
	class Fighter {
	public:
		Fighter(Kit kit, int maximum, int slots, Cooldowns saved = {});
		bool Cast(int slot, Time now, Target target = {});
		bool Block(Time now, bool frontal);
		bool Cover(Time now);
		bool RelayActive(Time now) const;
		int SlowPercent(Time now) const { return RelayActive(now) ? 40 : 0; }
		int Absorb(Time now, int incoming);
		// Return fire due since last update. A shot exists only while the turret is live.
		int Shots(Time now, bool fortified);
		bool Recover(Time now, bool pickup, bool eligible);
		void ResetRoom();
		int Energy() const { return energy; }
		const Effect& LastEffect() const { return effect; }
		const Cooldowns& Timers() const { return cooldowns; }
	private:
		struct Turret {
			Time built = 0, expires = 0, nextShot = 0, boostEnd = 0;
			int cover = 0;
			bool Live(Time now) const { return expires > now && now >= built; }
		};
		Kit kit;
		int maximum, energy, slots;
		Cooldowns cooldowns;
		Time brace = 0, wall = 0, shield = 0, relay = 0;
		int wallHits = 0, shieldLeft = 0;
		Turret towers[2]{};
		Effect effect{};
	};
}
