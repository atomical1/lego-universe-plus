#include "LivePilot.h"
#include "LiveSpar.h"
#include "PilotControls.h"
#include "Amf3.h"
#include <array>
#include <algorithm>
#include <cmath>

namespace Plus::LivePilot {
	namespace {
		constexpr auto Session = u"plusPortSession";
		constexpr auto Panel = u"plusPortPanel";
		constexpr auto Ticket = u"plusPortTicket";
		constexpr auto FirstLook = u"plusPilotHint";
		constexpr auto Root = "pilotPractice";
		struct Job {
			const char* id;
			const char* title;
			const char* hint;
			Pilot::View (*play)(Pilot::Room&);
			const char* flag;
			int target;
		};
		constexpr Job Jobs[] = {
			{"crane", "Swagger Town", "Balance the crane and ferry four units. Unlock a faster winch.", Pilot::Crane, "delivered", 4},
			{"statue", "The Original Copy", "Beat the tide. Get the statue ashore before the ship sails.", Pilot::Statue, "cargo", 3},
			{"freight", "Freight Yard", "Repair the loop and send two loads. Unlock a heavy cart.", Pilot::FreightYard, "loads", 3},
			{"drill", "End of the Line", "Bait the drill into both seams and pull out its power brick.", Pilot::Drill, "cabin", 3}
		};
		struct SessionData {
			int job = -1;
			uint32_t serial = 0;
			NiPoint3 start, right, forward;
			bool ready = true, grounded = true, replay = false;
			std::string replayXml;
			std::vector<Pilot::Choice> choices;
			int64_t deadline = 0;
		};

		bool Enabled() {
			return Game::config && Game::config->GetValue("plus_pilot") == "1";
		}

		bool Available() {
			if (!Game::server) return false;
			const auto zone = Game::server->GetZoneID();
			return zone == 1000 || zone == 1100 || zone == 1200;
		}

		void Tell(Entity* player, const std::string& text) {
			ChatPackets::SendSystemMessage(player->GetSystemAddress(), "[Pilot] " + text);
		}

		const tinyxml2::XMLElement* Profile(Entity* player) {
			const auto* root = player->GetCharacter()->GetXMLDoc().RootElement();
			const auto* plus = root ? root->FirstChildElement("plus") : nullptr;
			return plus ? plus->FirstChildElement(Root) : nullptr;
		}

		bool Complete(const tinyxml2::XMLElement* profile, int index) {
			const auto& job = Jobs[index];
			const auto* tag = profile ? profile->FirstChildElement(job.id) : nullptr;
			return tag && tag->IntAttribute(job.flag) == job.target;
		}

		std::string Caption(Entity* player, int index) {
			const auto* profile = Profile(player);
			const auto& job = Jobs[index];
			return std::string(Complete(profile, index) ? "Replay " :
				profile && profile->FirstChildElement(job.id) ? "Resume " : "") + job.title;
		}

		void Menu(Entity* player, int panel) {
			const auto ticket = player->GetVar<uint32_t>(Ticket) + 1;
			player->SetVar(Ticket, ticket);
			player->SetVar<int32_t>(Panel, panel);
			AMFArrayValue args;
			args.Insert("callbackClient", std::to_string(player->GetObjectID()));
			args.Insert("strIdentifier", "plusPilot" + std::to_string(ticket));
			args.Insert("title", std::string(panel == 1 ? "Practice routes" : panel == 2 ? "Port Plunder" : "Sector 6"));
			auto* options = args.InsertArray("options");
			for (int i = 0; i < 2; ++i) {
				auto* option = options->PushArray();
				const bool port = panel == 1 ? i == 0 : panel == 2;
				option->Insert("image", std::string(port ? "textures/ui/zone_thumnails/portobello.dds" :
					"textures/ui/zone_thumnails/robotcity.dds"));
				option->Insert("identifier", std::string(i == 0 ? "first" : "second"));
				if (panel == 1) {
					option->Insert("caption", std::string(port ? "Port Plunder" : "Sector 6"));
					option->Insert("tooltipText", std::string(port ? "Crane and statue practice" : "Freight and drill practice"));
				} else {
					const int index = (panel - 2) * 2 + i;
					option->Insert("caption", Caption(player, index));
					option->Insert("tooltipText", std::string(Jobs[index].hint));
				}
			}
			GameMessages::SendUIMessageServerToSingleClient(player, player->GetSystemAddress(), "QueueChoiceBox", args);
		}

		std::string Print(const tinyxml2::XMLElement& element) {
			tinyxml2::XMLPrinter out(nullptr, true);
			element.Accept(&out);
			return out.CStr();
		}

		void Stop(Entity* player, const std::string& reason) {
			Pause(player);
			Tell(player, reason);
		}

		void Advance(Entity* player, SessionData run, std::string action) {
			if (!player->GetCharacter() || player->GetIsDead() || !Available()) return Pause(player);
			auto* character = player->GetCharacter();
			const auto* saved = Profile(player);
			if (!Save::Compatible(character->GetXMLDoc()) || (saved && saved->NextSiblingElement(Root)))
				return Stop(player, "Unknown save format. Practice paused.");
			const auto& job = Jobs[run.job];
			const bool assist = run.job % 2 && Complete(saved, run.job - 1);
			tinyxml2::XMLDocument scratch;
			if (run.replay && !run.replayXml.empty()) {
				if (scratch.Parse(run.replayXml.c_str()) != tinyxml2::XML_SUCCESS)
					return Stop(player, "Replay ended. Your original clear is safe.");
			} else if (!run.replay && saved) scratch.InsertEndChild(saved->DeepClone(&scratch));
			else scratch.InsertEndChild(scratch.NewElement(Root));
			auto* profile = scratch.RootElement();
			auto* state = profile->FirstChildElement(job.id);
			if (state && state->NextSiblingElement(job.id)) return Stop(player, "Duplicate checkpoint. Practice paused.");
			if (!state) state = profile->InsertNewChildElement(job.id);
			const auto before = Print(*state);
			const auto now = LiveWall::Now();
			// Never apply an old direction after a timed change of choices.
			if (run.deadline && now >= run.deadline) action.clear();
			Pilot::Room room{*state, action, false, assist, now};
			auto view = job.play(room);
			if (view.invalid) return Stop(player, "Invalid practice checkpoint. Saved data left alone.");
			if (run.replay) run.replayXml = Print(*profile);
			else if (before != Print(*state) && !character->SavePilotCheckpoint(*profile))
				return Stop(player, "Couldn't save this move. Reconnect to reload your last checkpoint.");
			if (!view.message.empty()) Tell(player, view.message);
			if (Complete(profile, run.job)) {
				Tell(player, view.clue);
				return Stop(player, std::string(job.title) + (run.replay ? " replay complete." : " complete!") +
					(run.job == 0 ? " Try /pilot statue with the fast winch." :
					run.job == 2 ? " Try /pilot drill with the heavy cart." : " Use /pilot for another route."));
			}
			if (!view.clue.empty()) Tell(player, view.clue);
			const auto controls = Pilot::Controls(view);
			if (!controls.empty()) Tell(player, controls);
			GameMessages::DisplayTooltip tip;
			tip.target = player->GetObjectID();
			tip.text = GeneralUtils::ASCIIToUTF16((run.ready ? "" : "Return to center. ") +
				(controls.empty() ? view.clue : controls));
			tip.time = 5500;
			tip.show = true;
			tip.Send(player->GetSystemAddress());
			run.choices = std::move(view.choices);
			run.deadline = view.deadline;
			++run.serial;
			player->SetVar(Session, run);
			if (!run.deadline) return;
			const auto delay = std::max<int64_t>(1, run.deadline - now);
			player->AddCallbackTimer(static_cast<float>(delay) / 1000.f, [id = player->GetObjectID(), serial = run.serial] {
				auto* actor = Game::entityManager->GetEntity(id);
				if (!actor) return;
				const auto& current = actor->GetVar<SessionData>(Session);
				if (current.job >= 0 && current.serial == serial) Advance(actor, current, {});
			});
		}

		void Begin(Entity* player, int index) {
			if (!Available() || player->GetIsDead()) return;
			if (!player->GetVar<LiveWall::Lane>(LiveWall::Key).xml.empty()) LiveWall::Pause(player, "Wall practice paused.");
			if (player->GetVar<Spar::Run>(Spar::Key).active) Spar::Finish(player, "Sparring paused.");
			if (!player->GetVar<std::string>(u"plusConcert").empty()) {
				player->SetVar<std::string>(u"plusConcert", "");
				player->SetVar<int32_t>(u"plusConcertContact", 0);
			}
			Pause(player);
			SessionData run;
			run.job = index;
			run.serial = player->GetVar<SessionData>(Session).serial;
			run.start = player->GetPosition();
			run.right = QuatUtils::Right(player->GetRotation());
			run.forward = QuatUtils::Forward(player->GetRotation());
			run.replay = Complete(Profile(player), index);
			Tell(player, std::string(Jobs[index].title) + " | Practice only. Face forward. Step out and return here after each choice.");
			Tell(player, "You can also use /pilot 1, /pilot 2 and so on in the order shown. /pilot off pauses.");
			Advance(player, run, "resume");
		}

		void OnMove(Entity* player, const PositionUpdate& move) {
			if (!player || !player->GetCharacter() || player->GetIsDead()) return;
			if (!player->GetVar<bool>(FirstLook) && move.onGround && !move.onRail) {
				player->SetVar(FirstLook, true);
				Tell(player, "Type /pilot for Port Plunder and Sector 6 practice, or /plus for the job board.");
			}
			const auto& current = player->GetVar<SessionData>(Session);
			if (current.job < 0) return;
			const auto d = move.position - current.start;
			const float x = d.x * current.right.x + d.z * current.right.z;
			const float z = d.x * current.forward.x + d.z * current.forward.z;
			const float radius = std::max(std::abs(x), std::abs(z));
			if (radius > 18.f || std::abs(d.y) > 12.f || move.onRail)
				return Stop(player, "You left the practice area. Use /pilot to resume.");
			if (!current.ready) {
				if (move.onGround && radius < 1.8f) {
					auto run = current;
					run.ready = run.grounded = true;
					player->SetVar(Session, run);
					Tell(player, "Center.");
				}
				return;
			}
			const bool jump = current.grounded && !move.onGround && move.velocity.y > 0;
			if (current.grounded != move.onGround) {
				auto changed = current;
				changed.grounded = move.onGround;
				player->SetVar(Session, changed);
			}
			if (!jump && (!move.onGround || radius < 3.5f)) return;
			const int direction = jump ? 4 : std::abs(x) > std::abs(z) ? (x < 0 ? 0 : 1) : (z > 0 ? 2 : 3);
			const int option = current.choices.size() == 1 && direction == 2 ? 0 : direction;
			if (jump && current.choices.size() < 5) return;
			auto run = current;
			run.ready = false;
			if ((run.choices.size() == 1 && direction != 2) || option >= run.choices.size()) {
				player->SetVar(Session, run);
				return Tell(player, "Return to center first.");
			}
			Advance(player, run, run.choices[option].id);
		}

		void CommandHandler(Entity* player, const SystemAddress&, const std::string args) {
			if (!player || !player->GetCharacter()) return;
			if (args == "off") return Stop(player, "Practice paused.");
			if (!Available() || player->GetIsDead())
				return Tell(player, "Use /pilot on foot in Venture Explorer, Avant Gardens or Nimbus Station.");
			if (args.empty()) {
				Pause(player);
				return Menu(player, 1);
			}
			for (int i = 0; i < 4; ++i) if (args == Jobs[i].id) return Begin(player, i);
			const auto& current = player->GetVar<SessionData>(Session);
			if (args.size() == 1 && args[0] >= '1' && args[0] <= '5' && current.job >= 0) {
				const size_t index = args[0] - '1';
				if (index < current.choices.size()) return Advance(player, current, current.choices[index].id);
				return Tell(player, "That action is not available right now.");
			}
			Tell(player, "Use /pilot crane, /pilot freight, /pilot statue or /pilot drill.");
		}
	}

	bool Active(const Entity* player) {
		return player && player->GetVar<SessionData>(Session).job >= 0;
	}

	void Pause(Entity* player) {
		if (player->GetVar<int32_t>(Panel)) player->SetVar<int32_t>(Panel, 0);
		if (!Active(player)) return;
		SessionData idle;
		idle.serial = player->GetVar<SessionData>(Session).serial + 1;
		player->SetVar(Session, idle);
	}

	bool OnChoice(Entity* player, int button, std::u16string_view option, std::u16string_view identifier) {
		if (!identifier.starts_with(u"plusPilot")) return false;
		if (!player || !player->GetCharacter() || !Enabled() || !Available()) return true;
		const auto panel = player->GetVar<int32_t>(Panel);
		if (panel < 1 || panel > 3 ||
			identifier != GeneralUtils::ASCIIToUTF16("plusPilot" + std::to_string(player->GetVar<uint32_t>(Ticket)))) return true;
		player->SetVar<int32_t>(Panel, 0);
		if (button == -1 || (option != u"first" && option != u"second") || player->GetIsDead()) return true;
		const int index = option == u"second" ? 1 : 0;
		if (panel == 1) Menu(player, 2 + index);
		else Begin(player, (panel - 2) * 2 + index);
		return true;
	}

	void Describe(Entity* player) {
		Tell(player, "/pilot  |  Practice routes, no live payouts.");
		Tell(player, "Port Plunder  |  " + Caption(player, 0) + "  /  " + Caption(player, 1));
		Tell(player, "Sector 6  |  " + Caption(player, 2) + "  /  " + Caption(player, 3));
	}

	void Register() {
		if (!Enabled()) return;
		SlashCommandHandler::RegisterCommand({
			.help = "Try Port Plunder or Sector 6",
			.info = "Start /pilot on open ground. Choose crane, freight, statue or drill. /pilot off pauses.",
			.aliases = {"pilot"},
			.handle = CommandHandler,
			.requiredLevel = eGameMasterLevel::CIVILIAN
		});
		if (Available()) Entity::OnPlayerPositionUpdate.AddObserver(OnMove);
	}
}
