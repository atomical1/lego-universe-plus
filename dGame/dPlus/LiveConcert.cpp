#include "LiveConcert.h"
#include "LivePilot.h"
#include "ConcertStage.h"
#include "SaveSection.h"
#include "Character.h"
#include "ChatPackets.h"
#include "Entity.h"
#include "EntityManager.h"
#include "Game.h"
#include "GameMessages.h"
#include "GeneralUtils.h"
#include "PositionUpdate.h"
#include "QuickBuildComponent.h"
#include "SlashCommandHandler.h"
#include "dConfig.h"
#include "dServer.h"
#include "ePlayerFlag.h"

namespace Plus::LiveConcert {
	namespace {
		constexpr auto Session = u"plusConcert";
		constexpr auto LastPad = u"plusConcertContact";

		void Tell(Entity* player, const std::string& text) {
			ChatPackets::SendSystemMessage(player->GetSystemAddress(), "[Red Blocks] " + text);
		}

		bool Eligible(Entity* player) {
			return player && player->GetCharacter() && !player->GetIsDead() &&
				Game::server->GetZoneID() == 1200 && player->GetCharacter()->GetPlayerFlag(ePlayerFlag::JOINED_A_FACTION);
		}

		void ShowPads(Entity* player) {
			// Crates rotate on the Classic timer. Label only the player's current
			// copies, without spawning anything or changing the shared stage.
			for (const auto& pad : Pads) {
				if (!pad.group) continue;
				for (auto* crate : Game::entityManager->GetEntitiesInGroup(std::string("Crate_") + pad.group))
					GameMessages::SendDisplayChatBubble(crate->GetObjectID(),
						GeneralUtils::ASCIIToUTF16(pad.label), player->GetSystemAddress());
			}
		}

		void Pause(Entity* player) {
			player->SetVar<std::string>(Session, "");
			player->SetVar<int32_t>(LastPad, 0);
		}

		void Advance(Entity* player, std::string_view action) {
			auto* character = player->GetCharacter();
			const auto& doc = character->GetXMLDoc();
			const auto* plus = doc.RootElement() ? doc.RootElement()->FirstChildElement("plus") : nullptr;
			const auto* saved = plus ? plus->FirstChildElement("NS01") : nullptr;
			auto& current = player->GetVar<std::string>(Session);
			tinyxml2::XMLDocument scratch;
			if (!Save::Compatible(doc) || (saved && saved->NextSiblingElement("NS01")) ||
				(!current.empty() && scratch.Parse(current.c_str()) != tinyxml2::XML_SUCCESS)) {
				Pause(player);
				Tell(player, "Unknown concert save. Progress left untouched.");
				return;
			}
			if (!scratch.RootElement()) {
				if (saved) scratch.InsertEndChild(saved->DeepClone(&scratch));
				else scratch.InsertEndChild(scratch.NewElement("NS01"));
			}
			auto& state = *scratch.RootElement();
			const int stations = state.IntAttribute("stations");
			const int group = state.IntAttribute("group");
			const bool waiting = group == 2 && !state.IntAttribute("playing");
			const bool status = action.empty();
			if (!status) {
				if (action.starts_with("restore-") && stations == 15) return;
				if (!action.starts_with("restore-") && (stations != 15 || waiting != (action == "grille"))) return;
			}
			if (status && current.empty()) action = "resume";
			const auto view = Play(state, action);
			if (view.invalid) {
				Pause(player);
				Tell(player, "Invalid concert checkpoint. Progress left untouched.");
				return;
			}
			const int next = state.IntAttribute("group");
			const int mask = state.IntAttribute("stations");
			// Per-beat input is local to this entity. Relog resumes at the
			// beginning of the last unfinished phrase, even after a bad note.
			if (stations != mask || group != next) {
				if (!character->SavePilotCheckpoint(state)) {
					Pause(player);
					Tell(player, "Could not save the checkpoint. Reconnect before trying again.");
					return;
				}
			}
			if (next == 3) {
				Pause(player);
				Tell(player, group == 3 ? "A fifth part is already complete." :
					"Five parts in harmony! The missing drummer takes a bow. NS01 complete.");
				return;
			}
			tinyxml2::XMLPrinter printer(nullptr, true);
			scratch.Print(&printer);
			player->SetVar<std::string>(Session, printer.CStr());
			if (!view.message.empty()) Tell(player, view.message);
			if (mask != 15) {
				std::string missing;
				for (const auto& choice : view.choices)
					if (choice.label.starts_with("Restore ")) missing += choice.label.substr(7, choice.label.find(" /") - 7) + " ";
				Tell(player, "Four instruments. Five parts. Quick Build the missing instruments at Nimbus Station:" + missing);
			} else {
				if (status || stations != mask || group != next) {
					ShowPads(player);
					Tell(player, "Walk beside the four rotating crates. From the bass end: 1 Circle, 2 Triangle, 3 Square, 4 Star.");
				}
				if (next == 2 && !state.IntAttribute("playing"))
					Tell(player, "Find the fifth pulse on the dance floor between crates 2 and 3, toward the stage.");
				else Tell(player, view.clue);
			}
		}

		void CommandHandler(Entity* player, const SystemAddress&, const std::string args) {
			if (!player || !player->GetCharacter()) return;
			if (args == "off") {
				Pause(player);
				Tell(player, "Paused. Use /concert to resume.");
			} else if (!Eligible(player)) {
				Tell(player, "Join a faction, then use /concert at Nimbus Station.");
			} else if (!args.empty()) {
				Tell(player, "Use /concert for your next cue or /concert off to pause.");
			} else {
				LivePilot::Pause(player);
				Advance(player, {});
			}
		}

		void OnMove(Entity* player, const PositionUpdate& update) {
			if (player->GetVar<std::string>(Session).empty() || !update.onGround || update.onRail || !Eligible(player)) return;
			const auto& p = update.position;
			const int pad = Contact(p.GetX(), p.GetY(), p.GetZ());
			if (player->GetVar<int32_t>(LastPad) == pad) return;
			player->SetVar<int32_t>(LastPad, pad);
			if (pad) Advance(player, Pads[pad - 1].action);
		}
	}

	void Register() {
		if (!Game::config || Game::config->GetValue("plus_concert") != "1") return;
		SlashCommandHandler::RegisterCommand({
			.help = "Find the fifth musician at Red Blocks",
			.info = "After joining a faction, use /concert in Nimbus Station to start or resume. /concert off pauses.",
			.aliases = {"concert"},
			.handle = CommandHandler,
			.requiredLevel = eGameMasterLevel::CIVILIAN
		});
		if (Game::server->GetZoneID() == 1200) Entity::OnPlayerPositionUpdate.AddObserver(OnMove);
	}

	void OnBuilt(Entity* instrument, Entity* builder) {
		if (!instrument || !builder || builder->GetVar<std::string>(Session).empty() || !Eligible(builder)) return;
		const auto* build = instrument->GetComponent<QuickBuildComponent>();
		const auto action = Instrument(instrument->GetLOT());
		if (action.empty() || !build || build->GetState() != eQuickBuildState::COMPLETED || build->GetBuilder() != builder) return;
		Advance(builder, action);
	}
}
