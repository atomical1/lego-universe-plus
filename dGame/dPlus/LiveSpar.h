#pragma once
#include "LivePilot.h"

#include "Combat.h"
#include "LiveWall.h"

namespace Plus::Spar {
	// Short movement previews only. No live equipment, mastery or damage.
	inline constexpr auto Key = u"plusSpar";
	struct Run {
		bool active = false;
		Kit kit = Kit::Knight;
		Fighter fighter{Kit::Knight, 6, 5};
		NiPoint3 origin, right, forward;
		Time start = 0, built = 0, crossing = 0;
		uint32_t serial = 0;
		int stage = 0;
		bool grounded = true, warned = false, prompted = false, braced = false;
		float x = 0, z = 0, firstX = 0, firstZ = 0, span = 0;
	};

	inline void Cue(Entity* p, const std::string& text) {
		GameMessages::DisplayTooltip tip;
		tip.target = p->GetObjectID();
		tip.text = GeneralUtils::ASCIIToUTF16(text);
		tip.show = true;
		tip.time = 3500;
		tip.Send(p->GetSystemAddress());
		ChatPackets::SendSystemMessage(p->GetSystemAddress(), "[Practice] " + text);
	}

	inline void Finish(Entity* p, const std::string& message) {
		Run idle;
		idle.serial = p->GetVar<Run>(Key).serial + 1;
		p->SetVar(Key, idle);
		Cue(p, message);
	}

	inline bool Knight(Entity* p, Run& run, Time now, bool jumped) {
		const auto due = run.start + 4000 + 10000 * run.stage;
		const bool last = run.stage == 2;
		if (now >= due) {
			const bool stopped = last ? run.z < -1 && run.fighter.Cover(due) :
				run.fighter.Block(due, std::abs(run.x) <= 3 && std::abs(run.z) <= 3);
			if (!stopped) {
				Finish(p, last ? "No cover! Use /spar knight to retry." : "Missed the block. Stay centered and jump on GO. /spar knight retries.");
				return false;
			}
			if (++run.stage == 3) {
				Finish(p, "Two blocks and a wall save! Knight practice complete.");
				return false;
			}
			run.warned = run.prompted = run.braced = false;
			Cue(p, run.stage == 1 ? "Blocked! Stay centered for the second charge." : "Blocked! On the next warning, run BACK and stay there.");
		} else if (now >= due - 2000) {
			if (!run.warned) {
				Cue(p, last ? "Build cover! Run BACK three units and hold." : "Charge incoming! Wait for GO.");
				run.warned = true;
			}
			if (last && !run.braced && run.z <= -3 && std::abs(run.x) <= 3) {
				run.braced = run.fighter.Cast(5, now);
				if (run.braced) Cue(p, "Wall up! Hold behind it.");
			}
			if (!last && !run.prompted && now >= due - 550) {
				run.prompted = true;
				Cue(p, "GO! Jump!");
			}
			if (!last && jumped && !run.braced) {
				run.braced = run.fighter.Cast(4, now);
				if (run.braced && now <= due - 600) Cue(p, "Too early! Brace lasts 0.6 seconds.");
			}
		}
		return true;
	}

	inline bool Engineer(Entity* p, Run& run, Time now) {
		const auto x = run.x, z = run.z;
		const float distance = std::hypot(x - run.firstX, z - run.firstZ);
		if (run.stage == 3 && now >= run.crossing) {
			if (!run.fighter.RelayActive(run.crossing)) {
				Finish(p, "Relay expired before the crossing. Retry with /spar engineer.");
				return false;
			}
			run.stage = 4;
			Cue(p, "Courier slowed! Return to your LEFT tower to reclaim it.");
		}
		if (run.stage >= 1 && run.stage <= 4 && now >= run.built + 12000) {
			Finish(p, "Tower timed out. Use /spar engineer to try again.");
			return false;
		}
		if (!run.grounded) return true;
		if (!run.stage && x <= -2.4f && std::abs(z) <= 2 && run.fighter.Cast(1, now)) {
			run.firstX = x;
			run.firstZ = z;
			run.built = now;
			run.stage = 1;
			Cue(p, "Tower built! Cross the center and go three units RIGHT.");
		} else if (run.stage == 1 && x >= 2.4f && std::abs(z) <= 2) {
			if (distance > 8) {
				Finish(p, "Too far apart! Stay within eight units. /spar engineer retries.");
				return false;
			}
			if (run.fighter.Cast(3, now)) {
				run.span = distance;
				run.stage = 2;
				Cue(p, "Fortified tower built! Return to center to link them.");
			}
		} else if (run.stage == 2 && std::hypot(x, z) < 1.8f &&
			run.fighter.Cast(5, now, Target{.distance = run.span})) {
			run.stage = 3;
			run.crossing = now + 1800;
			Cue(p, "Relay linked! Hold for the courier.");
		} else if (run.stage == 4 && distance <= 2 && run.fighter.Cast(4, now)) {
			run.stage = 5;
			Cue(p, "One Imagination refunded. Run FORWARD past center to repair the bridge.");
		} else if (run.stage == 5 && z >= 4 && std::abs(x) <= 2 && run.fighter.Energy() >= 1) {
			Finish(p, "Bridge repaired with the refund! Engineer practice complete.");
			return false;
		}
		return true;
	}

	inline void Update(Entity* player, const PositionUpdate* move) {
		auto run = player->GetVar<Run>(Key);
		if (!run.active) return;
		const Time now = LiveWall::Now();
		if (player->GetIsDead() || !player->GetVar<LiveWall::Lane>(LiveWall::Key).xml.empty() ||
			now < run.start || now >= run.start + 45000 || (move && move->onRail))
			return Finish(player, "Practice ended. Use /spar to try again.");
		bool jumped = false;
		if (move) {
			const auto d = move->position - run.origin;
			run.x = d.x * run.right.x + d.z * run.right.z;
			run.z = d.x * run.forward.x + d.z * run.forward.z;
			if (std::hypot(run.x, run.z) > 18 || std::abs(d.y) > 12)
				return Finish(player, "Left the practice lane.");
			jumped = run.grounded && !move->onGround && move->velocity.y > 0;
			run.grounded = move->onGround;
		}
		if (!(run.kit == Kit::Knight ? Knight(player, run, now, jumped) : Engineer(player, run, now))) return;
		player->SetVar(Key, run);
		if (move) return;
		player->AddCallbackTimer(0.05f, [id = player->GetObjectID(), serial = run.serial] {
			auto* p = Game::entityManager->GetEntity(id);
			if (p && p->GetVar<Run>(Key).serial == serial) Update(p, nullptr);
		});
	}

	inline void OnMove(Entity* player, const PositionUpdate& update) {
		if (player->GetVar<Run>(Key).active) Update(player, &update);
	}

	inline void CommandHandler(Entity* player, const SystemAddress&, const std::string args) {
		if (!player || !player->GetCharacter()) return;
		if (args == "off") return Finish(player, "Practice stopped.");
		if (player->GetIsDead() || Game::server->GetZoneID() != 1100 || (args != "knight" && args != "engineer"))
			return Cue(player, "On flat ground in Avant Gardens use /spar knight or /spar engineer. No gear or rewards.");
		if (!player->GetVar<LiveWall::Lane>(LiveWall::Key).xml.empty())
			return Cue(player, "Use /wall off before starting practice.");
		LivePilot::Pause(player);
		Run run;
		run.active = true;
		run.serial = player->GetVar<Run>(Key).serial + 1;
		run.origin = player->GetPosition();
		run.right = QuatUtils::Right(player->GetRotation());
		run.forward = QuatUtils::Forward(player->GetRotation());
		run.start = LiveWall::Now();
		run.kit = args == "knight" ? Kit::Knight : Kit::Engineer;
		run.fighter = Fighter(run.kit, 6, 5);
		player->SetVar(Key, run);
		Cue(player, run.kit == Kit::Knight ? "Face forward and jump on GO to brace. Two blocks, then cover!" :
			"Keep the camera behind you. Walk three units LEFT to set a tower.");
		Update(player, nullptr);
	}

	inline void Register() {
		if (!Game::config || Game::config->GetValue("plus_spar") != "1") return;
		SlashCommandHandler::RegisterCommand({
			.help = "Try Knight or Engineer movement drills",
			.info = "Avant Gardens practice preview. /spar knight, /spar engineer or /spar off.",
			.aliases = {"spar"},
			.handle = CommandHandler,
			.requiredLevel = eGameMasterLevel::CIVILIAN
		});
		if (Game::server->GetZoneID() == 1100) Entity::OnPlayerPositionUpdate.AddObserver(OnMove);
	}
}
