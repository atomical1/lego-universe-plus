#include "Worlds.h"
#include "Pilot.h"
#include "LivePilot.h"
#include "SaveSection.h"
#include "Character.h"
#include "CharacterComponent.h"
#include "ChatPackets.h"
#include "Entity.h"
#include "EntityInfo.h"
#include "EntityManager.h"
#include "Game.h"
#include "GameMessages.h"
#include "GeneralUtils.h"
#include "PositionUpdate.h"
#include "SlashCommandHandler.h"
#include "Zone.h"
#include "dConfig.h"
#include "dNavMesh.h"
#include "dServer.h"
#include "dZoneManager.h"
#include "dpWorld.h"
#include "ePlayerFlag.h"
#include "eReplicaComponentType.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <string_view>

namespace Plus::Worlds {
	namespace {
		constexpr auto Key = u"plusExpedition";
		constexpr auto Flight = u"plusFlight";
		struct Station {
			LOT lot;
			float scale;
			const char* name;
			NiPoint3 point;
			LWOOBJID object = LWOOBJID_EMPTY;
		};
		// Dedicated clones only. All coordinates are snapped to the installed
		// Detour mesh and must have a complete path back to the spawn island.
		std::array<Station, 6> docks{{
			{4842, .24f, "Crane", {-87.700f, 233.630f, -189.980f}},
			{10560, .9f, "Ballast", {-109.700f, 234.430f, -148.230f}},
			{10564, .55f, "Pump", {-81.450f, 232.010f, -160.070f}},
			{2273, .65f, "East pier", {-78.450f, 232.630f, -175.980f}},
			{11357, .5f, "Fish plinth", {-110.700f, 232.430f, -173.730f}},
			{10627, .25f, "Ferry", {-101.940f, 231.630f, -187.280f}}
		}};
		std::array<Station, 6> yard{{
			{10564, .6f, "Turnout", {-185.200f, 217.288f, 172.000f}},
			{10576, .9f, "West ore", {-178.049f, 217.288f, 157.151f}},
			{10578, .9f, "East ore", {-178.049f, 217.288f, 186.849f}},
			{10673, .8f, "Forge", {-163.200f, 217.288f, 150.000f}},
			{10211, .38f, "Drill", {-144.200f, 217.288f, 172.000f}},
			{11416, .45f, "Lookout", {-163.200f, 217.288f, 194.000f}}
		}};
		bool launched = false;
		bool Harbor() { return Game::server->GetZoneID() == Port; }
		auto& Stops() { return Harbor() ? docks : yard; }
		struct RouteState {
			bool arrived = false;
			int contact = -1, job = -1;
			uint32_t serial = 0;
			int64_t deadline = 0;
			std::array<std::string, 6> actions{}, labels{};
			std::string objective;
		};
		struct Job {
			const char* key;
			const char* finish;
			int value;
			Pilot::View (*play)(Pilot::Room&);
		};
		constexpr Job jobs[]{
			{"PP02", "delivered", 4, Pilot::Crane}, {"PPStatue", "cargo", 3, Pilot::Statue},
			{"S602Yard", "loads", 3, Pilot::FreightYard}, {"S6Drill", "cabin", 3, Pilot::Drill}
		};
		int64_t Now() {
			using namespace std::chrono;
			return duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count();
		}
		void Tell(Entity* p, const std::string& text) {
			ChatPackets::SendSystemMessage(p->GetSystemAddress(), "[Expedition] " + text);
		}
		void Label(Entity* p, int slot, const std::string& text) {
			const auto& station = Stops()[slot];
			if (station.object) GameMessages::SendDisplayChatBubble(station.object,
				GeneralUtils::ASCIIToUTF16(text), p->GetSystemAddress());
		}
		const tinyxml2::XMLElement* Data(Entity* p, const char* name) {
			const auto* root = p->GetCharacter()->GetXMLDoc().RootElement();
			const auto* plus = root ? root->FirstChildElement("plus") : nullptr;
			return plus ? plus->FirstChildElement(name) : nullptr;
		}
		bool Cleared(Entity* p, int job) {
			const auto* state = Data(p, jobs[job].key);
			return state && state->IntAttribute(jobs[job].finish) == jobs[job].value;
		}
		bool Member(Entity* p) {
			return p && p->GetCharacter() && p->GetCharacter()->GetPlayerFlag(ePlayerFlag::JOINED_A_FACTION);
		}
		bool RecordFlight(Entity* p, unsigned map, uint64_t id, bool resolve) {
			tinyxml2::XMLDocument doc;
			auto* flight = doc.NewElement("flight");
			doc.InsertEndChild(flight);
			flight->SetAttribute("map", map);
			flight->SetAttribute("id", id);
			flight->SetAttribute("resolve", resolve);
			return p->GetCharacter()->SavePilotCheckpoint(*flight);
		}
		bool Recover(Entity* p) {
			const auto* trip = Data(p, "trip");
			if (!trip) return true;
			return RecordFlight(p, 0, trip->Unsigned64Attribute("id"), true);
		}

		void Travel(Entity* p, unsigned map) {
			auto* character = p->GetComponent<CharacterComponent>();
			if (!character || !Game::zoneManager->CheckIfAccessibleZone(map))
				return Tell(p, "Destination unavailable. You are still at the departure point.");
			const auto stamp = static_cast<uint64_t>(Now());
			if (p->GetVar<uint64_t>(Flight) + 30000 > stamp) return Tell(p, "Waiting for the shuttle.");
			if (map != Nimbus && (!Enabled() || !Member(p) || Game::server->GetZoneID() != Nimbus))
				return Tell(p, "Join a faction and depart from Nimbus Station.");
			if (Enabled() && (!Recover(p) || !RecordFlight(p, map, stamp, false))) {
				if (map != Nimbus) return Tell(p, "Could not confirm the route or save your return. Shuttle cancelled.");
				Tell(p, "Taking the emergency shuttle to Nimbus.");
			}
			p->SetVar<uint64_t>(Flight, stamp);
			LivePilot::Pause(p);
			p->SetVar<std::string>(u"plusConcert", "");
			auto state = p->GetVar<RouteState>(Key);
			state.job = -1;
			++state.serial;
			p->SetVar(Key, state);
			Tell(p, map == Nimbus ? "Returning to Nimbus Station." :
				map == Port ? "Next stop, Port Plunder!" : "All aboard for Sector 6!");
			character->SendToZone(map, map == Nimbus ? 0 : Clone);
			p->AddCallbackTimer(30.f, [id = p->GetObjectID(), stamp] {
				auto* actor = Game::entityManager->GetEntity(id);
				if (!actor || !actor->GetCharacter() || actor->GetVar<uint64_t>(Flight) != stamp) return;
				actor->SetVar<uint64_t>(Flight, 0);
				if (Enabled() && !Recover(actor)) return Tell(actor, "Shuttle timed out. Reconnect to recover your departure.");
				Tell(actor, "Shuttle timed out. Your progress is saved. Use /voyage to try again.");
			});
		}

		// Different choices on the same step must be physically distinct.
		int Slot(std::string_view id) {
			if (id == "lower" || id == "brace" || id == "crank" ||
				id == "winch" || id == "junction" || id == "step") return 0;
			if (id == "block" || id == "west" || id == "pontoon" || id == "a" ||
				id == "bait-left" || id == "float" || id == "build" || id == "latch") return 1;
			if (id == "flood" || id == "east" || id == "b" ||
				id == "bait-right" || id == "copy" || id == "launch") return 2;
			if (id == "untangle" || id == "half" || id == "both" || id == "test" || id == "bait-wall" ||
				id == "distract" || id == "ride" || id == "cart") return 3;
			if (id == "brick" || id == "place" || id == "reinforce" || id == "dismantle" || id == "release") return 4;
			return 5; // roof, pickup, scout, ferry all, bell
		}
		std::string Directions(Entity* p, const NiPoint3& point) {
			const auto d = point - p->GetPosition();
			const auto forward = QuatUtils::Forward(p->GetRotation());
			const auto right = QuatUtils::Right(p->GetRotation());
			const auto x = d.x * right.x + d.z * right.z, z = d.x * forward.x + d.z * forward.z;
			const char* side = std::abs(x) > std::abs(z) ? (x < 0 ? "left" : "right") : (z > 0 ? "ahead" : "behind");
			return std::string(side) + " " + std::to_string(int(std::hypot(x, z)));
		}

		void Guide(Entity* p, const RouteState& run) {
			if (!launched) return Tell(p, "Course unavailable. Use /voyage home.");
			if (run.job < 0) {
				const int first = Harbor() ? 0 : 2;
				Label(p, 0, Harbor() ? "Swagger Town" : "Freight Yard");
				Label(p, 4, Harbor() ? "The Original Copy" : "End of the Line");
				Tell(p, std::string(Harbor() ? "Port Plunder" : "Sector 6") + " | Walk to the " + Stops()[0].name +
					(Cleared(p, first) ? " (complete)" : " for work") + " or the " + Stops()[4].name +
					(Cleared(p, first + 1) ? " (complete)." : " for the finale."));
				Tell(p, "/voyage repeats directions. /voyage pause switches jobs. /voyage home returns to Nimbus.");
			} else if (!run.objective.empty()) Tell(p, run.objective);
			std::string routes;
			for (int i = 0; i < 6; ++i) {
				if (run.job < 0 ? i != 0 && i != 4 : run.actions[i].empty()) continue;
				const auto& station = Stops()[i];
				if (!routes.empty()) routes += " | ";
				if (run.job >= 0) {
					Label(p, i, run.labels[i]);
					routes += run.labels[i] + " @ ";
				}
				routes += std::string(station.name) + " " + Directions(p, station.point);
			}
			if (!routes.empty()) {
				Tell(p, routes);
				GameMessages::DisplayTooltip cue;
				cue.target = p->GetObjectID();
				cue.show = true;
				cue.time = 6500;
				cue.text = GeneralUtils::ASCIIToUTF16(routes);
				cue.Send(p->GetSystemAddress());
			}
		}

		void Step(Entity* p, RouteState run, std::string action) {
			if (run.job < 0 || !Destination() || !Member(p) || p->GetIsDead()) return;
			const auto& job = jobs[run.job];
			tinyxml2::XMLDocument doc;
			const auto* saved = Data(p, job.key);
			doc.InsertEndChild(saved ? saved->DeepClone(&doc) : doc.NewElement(job.key));
			auto& state = *doc.RootElement();
			const auto now = Now();
			if (run.deadline && now >= run.deadline) action.clear();
			const bool assist = run.job % 2 && Cleared(p, run.job - 1);
			Pilot::Room input{state, action, false, assist, now};
			auto view = job.play(input);
			++run.serial;
			run.actions = {};
			run.deadline = view.deadline;
			run.objective = view.clue;
			if (view.invalid || !p->GetCharacter()->SavePilotCheckpoint(state)) {
				run.job = -1;
				p->SetVar(Key, run);
				return Tell(p, "Checkpoint unavailable. Reconnect to restore the last saved objective.");
			}
			if (!action.empty() && action != "resume" && run.contact >= 0)
				GameMessages::SendPlayFXEffect(Stops()[run.contact].object, 507, u"create",
					"BrickFadeUpVisCompleteEffect", LWOOBJID_EMPTY, .4f, 1.f, false);
			if (!view.message.empty()) Tell(p, view.message);
			if (Cleared(p, run.job)) {
				Tell(p, view.clue);
				run.job = -1;
				p->SetVar(Key, run);
				return Guide(p, run);
			}
			for (const auto& c : view.choices) {
				const int slot = Slot(c.id);
				run.actions[slot] = c.id;
				run.labels[slot] = c.label;
			}
			p->SetVar(Key, run);
			Guide(p, run);
			if (run.deadline) {
				const float delay = static_cast<float>(std::max<int64_t>(1, run.deadline - now)) / 1000.f;
				p->AddCallbackTimer(delay, [id = p->GetObjectID(), serial = run.serial] {
					auto* actor = Game::entityManager->GetEntity(id);
					if (!actor) return;
					const auto& current = actor->GetVar<RouteState>(Key);
					if (current.serial == serial) Step(actor, current, {});
				});
			}
		}

		void Move(Entity* p, const PositionUpdate& move) {
			if (!p || !p->GetCharacter() || !move.onGround || move.onRail) return;
			const auto& current = p->GetVar<RouteState>(Key);
			if (!current.arrived) {
				if (p->GetVar<uint64_t>(Flight)) return;
				auto run = current;
				run.arrived = true;
				p->SetVar(Key, run);
				if (Enabled() && !Recover(p)) return Tell(p, "Flight record could not be restored. Use /voyage home.");
				if (!Destination()) {
					if (Member(p)) Tell(p, "Shuttles open! /voyage port for Port Plunder or /voyage rail for Sector 6.");
					return;
				}
				Guide(p, run);
				return;
			}
			if (!Destination() || !launched || !Member(p) || p->GetIsDead() ||
				p->GetVar<uint64_t>(Flight) + 30000 > static_cast<uint64_t>(Now())) return;
			int contact = -1;
			for (int i = 0; i < 6; ++i) {
				if (NiPoint3::Distance(move.position, Stops()[i].point) <= 5.5f) { contact = i; break; }
			}
			if (contact == current.contact) return;
			auto run = current;
			run.contact = contact;
			p->SetVar(Key, run);
			if (contact < 0) return;
			if (run.job < 0 && (contact == 0 || contact == 4)) {
				run.job = (Harbor() ? 0 : 2) + (contact == 4);
				if (Cleared(p, run.job)) return Tell(p, "Already cleared. Check /rewards for your receipts.");
				run.deadline = 0;
				return Step(p, run, "resume");
			}
			if (run.job >= 0 && !run.actions[contact].empty()) return Step(p, run, run.actions[contact]);
			Guide(p, run);
		}

		void Command(Entity* p, const SystemAddress&, const std::string args) {
			if (!p || !p->GetCharacter() || p->GetIsDead()) return;
			if (Destination()) {
				if (args == "home") return Travel(p, Nimbus);
				auto run = p->GetVar<RouteState>(Key);
				if (args == "pause") {
					++run.serial;
					run.job = -1;
					run.deadline = 0;
					p->SetVar(Key, run);
				}
				return Guide(p, run);
			}
			if (Game::server->GetZoneID() != Nimbus || !Member(p))
				return Tell(p, "Join a faction, then take the shuttle at Nimbus Station.");
			if (args == "port" || args == "rail") return Travel(p, args == "port" ? Port : Sector);
			Tell(p, "/voyage port for Port Plunder. /voyage rail for Sector 6. Each chapter pays 6,890 U-Score, 3,000 coins and 60 tokens.");
		}

		void FittingCommand(Entity* p, const SystemAddress&, const std::string args) {
			if (!Enabled() || !Member(p) || p->GetIsDead()) return;
			if (args.size() < 3 || (args[0] != '2' && args[0] != '3') || args[1] != ' ') {
				Tell(p, "Use /fit 2 weapon or /fit 3 chest. Choose head, chest, legs, weapon, offhand or back.");
				Tell(p, "Rank 2 at Nimbus Plaza, rank 3 at Nexus Tower. Knight or Engineer only.");
				const auto zone = Game::server->GetZoneID();
				if (zone != Nimbus && zone != 1900) return;
				const bool knight = p->GetCharacter()->GetPlayerFlag(ePlayerFlag::SENTINEL_FACTION);
				if (!knight && !p->GetCharacter()->GetPlayerFlag(ePlayerFlag::ASSEMBLY_FACTION)) return;
				const LOT lot = zone == Nimbus ? (knight ? 6631 : 6633) : (knight ? 13376 : 13380);
				for (auto* vendor : Game::entityManager->GetEntitiesByLOT(lot)) {
					if (!vendor) continue;
					GameMessages::SendDisplayChatBubble(vendor->GetObjectID(), u"Faction fittings", p->GetSystemAddress());
					return Tell(p, "Your faction vendor is " + Directions(p, vendor->GetPosition()) + " studs. Stand next to them to redeem.");
				}
				return Tell(p, "The vendor is unavailable here. Your voucher is safe.");
			}
			const int rank = args[0] - '0';
			const auto* ledger = Data(p, "rewards");
			if (!ledger || !ledger->Attribute(rank == 2 ? "voucher2" : "voucher3", "pending"))
				return Tell(p, "No unspent voucher for that rank. Check /rewards.");
			if (Game::server->GetZoneID() != (rank == 2 ? Nimbus : 1900))
				return Tell(p, rank == 2 ? "Visit your Nimbus Plaza faction vendor." : "Visit your Nexus Tower faction vendor.");
			tinyxml2::XMLDocument doc;
			auto* request = doc.NewElement("plusFittingRequest");
			doc.InsertEndChild(request);
			request->SetAttribute("rank", rank);
			request->SetAttribute("choice", args.c_str() + 2);
			if (!p->GetCharacter()->SavePilotCheckpoint(*request)) {
				Tell(p, "No fitting issued. Stand next to your vendor, choose an unowned piece and leave room for the gear and book.");
				Tell(p, rank == 2 ? "Requires level 15 and rank 1 Knight or Engineer." : "Requires level 30 and rank 2 Knight or Engineer.");
			}
		}

		void Receipts(Entity* p, const SystemAddress&, const std::string) {
			if (!p || !p->GetCharacter()) return;
			const auto* ledger = Data(p, "rewards");
			if (!ledger) return Tell(p, "No payouts yet. Join a faction and try /voyage at Nimbus Station.");
			std::string earned;
			for (auto* row = ledger->FirstChildElement(); row; row = row->NextSiblingElement()) {
				if (!row->Attribute("native")) continue;
				if (!earned.empty()) earned += ", ";
				earned += row->Name();
			}
			Tell(p, "First clears: " + earned + ". Lifetime faction tokens: " + std::to_string(ledger->IntAttribute("tokens")) + ".");
			if (ledger->Attribute("voucher2", "pending")) Tell(p, "Rank 2 voucher ready. Visit your Nimbus Plaza vendor and use /fit.");
			if (ledger->Attribute("voucher3", "pending")) Tell(p, "Rank 3 voucher ready. Visit your Nexus Tower vendor and use /fit.");
		}

		bool Build() {
			auto* mesh = dpWorld::GetNavMesh();
			if (!mesh || !mesh->IsNavmeshLoaded()) return false;
			const auto spawn = Game::zoneManager->GetZone()->GetSpawnPos();
			const auto start = mesh->NearestPoint(spawn, 4.f);
			if (NiPoint3::Distance(start, spawn) > 4.f || start == NiPoint3Constant::ZERO) return false;
			for (const auto& stop : Stops()) {
				const auto route = mesh->GetPath(start, stop.point);
				if (route.empty() || NiPoint3::Distance(route.back(), stop.point) > 1.5f) {
					LOG("Plus: no path from spawn to %s", stop.name);
					return false;
				}
			}
			for (auto& stop : Stops()) {
				EntityInfo info;
				info.lot = stop.lot;
				info.scale = stop.scale;
				info.pos = stop.point;
				info.rot = QuatUtils::IDENTITY;
				auto* object = Game::entityManager->CreateEntity(info);
				if (!object) return false;
				Game::entityManager->ConstructEntity(object);
				stop.object = object->GetObjectID();
				LOG("Plus station %s LOT %i at %.2f %.2f %.2f", stop.name, info.lot, info.pos.x, info.pos.y, info.pos.z);
			}
			return true;
		}
	}

	void Register() {
		if (!Enabled() && !Destination()) return;
		SlashCommandHandler::RegisterCommand({
			.help = "Fly to Port Plunder or Sector 6",
			.info = "/voyage port or /voyage rail at Nimbus Station. /voyage home returns.",
			.aliases = {"voyage"}, .handle = Command, .requiredLevel = eGameMasterLevel::CIVILIAN
		});
		SlashCommandHandler::RegisterCommand({
			.help = "See expedition rewards",
			.info = "Use /rewards to see your permanent first clears and mailed tokens.",
			.aliases = {"rewards"}, .handle = Receipts, .requiredLevel = eGameMasterLevel::CIVILIAN
		});
		SlashCommandHandler::RegisterCommand({
			.help = "Redeem a Knight or Engineer fitting voucher",
			.info = "Use /fit at your faction vendor for gear and any missing rank book.",
			.aliases = {"fit"}, .handle = FittingCommand, .requiredLevel = eGameMasterLevel::CIVILIAN
		});
		const auto zone = Game::server->GetZoneID();
		if (zone == Nimbus || zone == 1900) {
			// Native faction vendors are spawned on world ticks after zone setup.
			if (auto* control = Game::entityManager->GetZoneControlEntity()) control->AddCallbackTimer(2.f, [zone] {
				for (const LOT lot : {zone == Nimbus ? 6631 : 13376, zone == Nimbus ? 6633 : 13380}) {
					const auto vendors = Game::entityManager->GetEntitiesByLOT(lot);
					LOG("Plus fitting vendor %i in zone %i: %i available", lot, zone, int(vendors.size()));
					if (vendors.empty()) {
						for (auto* actor : Game::entityManager->GetEntitiesByComponent(eReplicaComponentType::VENDOR))
							LOG("Plus vendor candidate %i", actor->GetLOT());
						break;
					}
				}
			});
		}
		if (Destination()) {
			launched = Enabled() && Game::zoneManager->CheckIfAccessibleZone(Game::server->GetZoneID()) &&
				Game::zoneManager->CheckIfAccessibleZone(Nimbus) && Build();
			LOG("Plus expedition %i ready: %i", Game::server->GetZoneID(), launched);
		}
		if (Destination() || Game::server->GetZoneID() == Nimbus) Entity::OnPlayerPositionUpdate.AddObserver(Move);
	}
}
