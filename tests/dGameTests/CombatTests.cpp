#include "Combat.h"

#include <cstdlib>
#include <iostream>
#include <string_view>

using namespace Plus;

namespace {

[[noreturn]] void Fail(std::string_view message) {
    std::cerr << "CombatTests: " << message << '\n';
    std::exit(EXIT_FAILURE);
}

void Require(bool condition, std::string_view message) {
    if (!condition) Fail(message);
}

void KnightBrace() {
    Fighter f(Kit::Knight, 20, 6);
    Require(f.Cast(4, 0), "Knight slot 4 should create a brace");
    Require(f.Block(0, true), "brace should block at activation");
    Require(!f.Block(599, true), "brace should block only once");

    Fighter window(Kit::Knight, 20, 6);
    Require(window.Cast(4, 0), "brace setup failed");
    Require(window.Block(599, true), "brace should remain live before 600 ms");
    Fighter expired(Kit::Knight, 20, 6);
    Require(expired.Cast(4, 0), "brace expiry setup failed");
    Require(!expired.Block(600, true), "brace should expire at 600 ms");
    Require(!expired.Cast(4, 6999), "brace cooldown should still be active");
    Require(expired.Cast(4, 7000), "brace should be available at 7000 ms");

    Fighter rear(Kit::Knight, 20, 6);
    Require(rear.Cast(4, 0), "rear-hit setup failed");
    Require(!rear.Block(10, false), "brace should not block a non-frontal hit");
}

void KnightWall() {
    Fighter f(Kit::Knight, 20, 6);
    Require(f.Cast(5, 0), "Knight slot 5 wall should build");
    Require(f.Energy() == 17, "wall should cost 3 energy");
    Require(f.Cover(1), "wall should cover first hit");
    Require(f.Cover(2), "wall should cover second hit");
    Require(f.Cover(3), "wall should cover third hit");
    Require(!f.Cover(4), "wall should cover only three hits");

    Fighter live(Kit::Knight, 20, 6);
    Require(live.Cast(5, 0), "live-wall setup failed");
    Require(live.Cast(6, 100), "slot 6 should consume a live wall once");
    Require(!live.Cast(6, 101), "slot 6 should not consume the same wall twice");

    Fighter locked(Kit::Knight, 20, 4);
    const int energy = locked.Energy();
    Require(!locked.Cast(5, 0) && !locked.Cast(6, 0),
            "Knight slots 5 and 6 should be locked with four trained slots");
    Require(locked.Energy() == energy, "locked builds should cost no energy");
}

void EngineerTurret() {
    Fighter f(Kit::Engineer, 20, 6);
    Require(f.Cast(1, 0), "Engineer slot 1 turret should build");
    Require(f.Energy() == 18, "turret should cost 2 energy");
    Target ordinary;
    Require(f.Cast(4, 1001, ordinary), "old turret should be repackable");
    Require(f.Energy() == 19, "repacking should return one energy");
    Require(!f.Cast(4, 1002, ordinary), "turret should return energy only once");

    Fighter fresh(Kit::Engineer, 20, 6);
    Require(fresh.Cast(1, 0), "fresh turret setup failed");
    Require(!fresh.Cast(4, 1000, ordinary), "turret should not repack at exactly 1000 ms");
    Require(fresh.Cast(4, 1001, ordinary), "turret should repack after 1000 ms");
}

void EngineerFortifiedAndReset() {
    Fighter f(Kit::Engineer, 20, 6);
    Require(f.Cast(3, 0), "Engineer slot 3 fortified turret should build");
    Require(f.Energy() == 17, "fortified turret should cost 3 energy");
    Target fortified;
    fortified.fortified = true;
    Require(f.Cast(4, 1001, fortified), "fortified turret should repack after 1000 ms");
    Require(f.Energy() == 18, "fortified repack should return one energy");

    Fighter reset(Kit::Engineer, 20, 6);
    Require(reset.Cast(1, 0), "reset turret setup failed");
    reset.ResetRoom();
    Require(!reset.Cast(1, 100, Target{false, true, false, 2}),
            "invalid target should fail after reset");
    Require(reset.Cast(1, 7000), "reset should discard construct and preserve expired cooldown");

    Fighter cooldown(Kit::Engineer, 20, 6);
    Require(cooldown.Cast(1, 0), "cooldown setup failed");
    cooldown.ResetRoom();
    Require(!cooldown.Cast(1, 100), "room reset should not clear cooldown");
    Require(cooldown.Cast(1, 12000), "turret should be available at 12-second expiry");
}

void EngineerRelay() {
    Fighter relay(Kit::Engineer, 20, 6);
    Require(!relay.Cast(5, 0), "relay needs two machines");
    Require(relay.Cast(1, 0) && relay.Cast(3, 0), "relay setup");
    Target near;
    near.distance = 8.0;
    Require(relay.Cast(5, 0, near), "relay should activate at 8 meters");
    Require(relay.RelayActive(1), "relay should be active before five seconds");
    Require(!relay.RelayActive(5000), "relay should end at five seconds");

    Fighter tooFar(Kit::Engineer, 20, 6);
    Require(tooFar.Cast(1, 0) && tooFar.Cast(3, 0), "distance setup");
    Target far;
    far.distance = 8.01;
    Require(!tooFar.Cast(5, 0, far), "relay should reject distance over 8 meters");

    Fighter leaveEither(Kit::Engineer, 20, 6);
    Require(leaveEither.Cast(1, 0) && leaveEither.Cast(3, 0), "relay exit setup");
    Require(leaveEither.Cast(5, 0, near), "relay leave-test setup failed");
    Require(leaveEither.Cast(4, 1001), "consume linked machine");
    Require(!leaveEither.RelayActive(1001), "relay should end when either participant leaves");
}

void InvalidAndEnergy() {
    Fighter f(Kit::Knight, 20, 6);
    const int start = f.Energy();
    Require(!f.Cast(99, 0), "unknown slot should fail");
    Require(f.Energy() == start, "invalid slot should cost no energy");
    Target invalid;
    invalid.valid = false;
    Require(!f.Cast(4, 0, invalid), "invalid target should fail");
    Require(f.Energy() == start, "invalid target should cost no energy");
    Require(f.Cast(4, 0) && f.Energy() == start,
            "successful cast should charge only its listed cost");
}

} // namespace

int main() {
    KnightBrace();
    KnightWall();
    EngineerTurret();
    EngineerFortifiedAndReset();
    EngineerRelay();
    InvalidAndEnergy();
    Fighter knight(Kit::Knight, 12, 5);
    Require(knight.Cast(4, 3600) && knight.Block(4000, true) &&
            knight.LastEffect().hundredthsPerHit == 150, "first pass");
    Require(knight.Cast(4, 13800) && knight.Block(14000, true), "second pass");
    Require(knight.Cast(5, 22500) && knight.Cover(24000), "protect cart");
    Require(!knight.Cast(6, 24001), "no Rally in trial");
    Require(!knight.Cover(30500), "wall expired");
    Fighter k(Kit::Knight, 20, 6);
    Require(k.Cast(1, 0, {true, true, false, 4}) && k.LastEffect().dashMeters == 4 &&
            k.LastEffect().staggerMs == 1000, "rush");
    Require(k.Cast(2, 0) && k.LastEffect().hits == 2 && k.LastEffect().hundredthsPerHit == 75, "whirlwind");
    Require(k.Cast(3, 0) && k.Absorb(1, 2) == 0 && k.Absorb(2, 3) == 2, "shield");
    Require(k.Recover(10, false, true) && !k.Recover(11, false, true), "combo throttle");
    Require(k.Recover(10, true, true) && !k.Recover(100, true, true), "pickup throttle");
    Fighter relog(Kit::Knight, 20, 6, k.Timers());
    Require(!relog.Cast(1, 7999) && relog.Cast(1, 8000), "relog cooldown");
    Fighter e(Kit::Engineer, 20, 6);
    Require(!e.Cast(6, 0) && e.Energy() == 20, "no overclock on missing tower");
    Require(e.Cast(1, 0) && e.Cast(6, 0), "overclock");
    Require(e.Shots(4000, false) == 8 && e.Shots(7000, false) == 0, "fire and cool");
    Require(e.Shots(8000, false) == 1 && e.LastEffect().hundredthsPerHit == 35, "fire again");
    Require(!e.Cast(4, 12000) && !e.Shots(12000, false), "expired turret");
    Require(e.Cast(2, 12000) && e.LastEffect().suspendMs == 2000, "magnet");
    Require(e.Cast(3, 12000) && e.Cover(12000) && e.Cover(12001) && !e.Cover(12002), "fortification");
    Fighter low(Kit::Engineer, 1, 6);
    Require(!low.Cast(1, 0) && low.Energy() == 1, "insufficient energy");
    Damage partial;
    Require(partial.Add(0, 75) == 0 && partial.Add(1, 75) == 1 &&
            partial.Add(4000, 50) == 0, "fractional expiry");
    return EXIT_SUCCESS;
}
