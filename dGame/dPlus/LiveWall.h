#pragma once
#include "LivePilot.h"

#include "Character.h"
#include "ChatPackets.h"
#include "Entity.h"
#include "EntityManager.h"
#include "Game.h"
#include "GameMessages.h"
#include "GeneralUtils.h"
#include "Pilot.h"
#include "PositionUpdate.h"
#include "SaveSection.h"
#include "SlashCommandHandler.h"
#include "dConfig.h"
#include "dServer.h"
#include "ePlayerFlag.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>

namespace Plus::LiveWall {
	// A private practice lane. The axes stay fixed when the player turns.
	// Only the objective goes into character XML. No Classic object changes.
	struct Lane {
		NiPoint3 origin, right, forward;
		std::string xml;
		uint32_t revision = 0;
		bool centered = true;
	};
	inline constexpr auto Key = u"plusWallPractice";

	inline void Tell(Entity* player, const std::string& message) {
		ChatPackets::SendSystemMessage(player->GetSystemAddress(), "[Wall] " + message);
	}

	inline void Cue(Entity* player, const std::string& text, int ms = 5500) {
		GameMessages::DisplayTooltip tip;
		tip.target = player->GetObjectID();
		tip.show = true;
		tip.text = GeneralUtils::ASCIIToUTF16(text);
		tip.time = ms;
		tip.Send(player->GetSystemAddress());
		Tell(player, text);
	}

	inline bool Eligible(Entity* player) {
		return player && player->GetCharacter() && !player->GetIsDead() &&
			Game::server->GetZoneID() == 1100 && player->GetCharacter()->GetPlayerFlag(ePlayerFlag::JOINED_A_FACTION);
	}

	inline void Pause(Entity* player, const std::string& message) {
		Lane idle;
		idle.revision = player->GetVar<Lane>(Key).revision + 1;
		player->SetVar(Key, idle);
		Tell(player, message);
	}

	inline int64_t Now() {
		using namespace std::chrono;
		return duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count();
	}

	inline std::string Prompt(const tinyxml2::XMLElement& state) {
		if (state.Int64Attribute("charge")) return "Incoming! Get back to center before impact.";
		if (state.Int64Attribute("exposed")) {
			const int mask = state.IntAttribute("catches");
			return mask == 1 ? "Shell open! Run RIGHT!" : mask == 2 ? "Shell open! Run LEFT!" : "Shell open! Run LEFT or RIGHT!";
		}
		const std::string cart = state.Int64Attribute("web") ? " BACK cuts the web." : "";
		if (state.IntAttribute("catches") == 3) return "FORWARD releases the latch." + cart;
		if (!state.IntAttribute("pile")) return "LEFT or RIGHT lures it into a post. BACK dodges.";
		if (!state.IntAttribute("energy")) return "FORWARD collects practice Imagination." + cart;
		return "LEFT builds a barricade. RIGHT builds a bouncer." + cart;
	}

	inline void Step(Entity* player, Lane lane, std::string_view action) {
		auto* character = player->GetCharacter();
		tinyxml2::XMLDocument room;
		if (lane.xml.empty()) {
			const auto& doc = character->GetXMLDoc();
			const auto* plus = doc.RootElement() ? doc.RootElement()->FirstChildElement("plus") : nullptr;
			const auto* saved = plus ? plus->FirstChildElement("AG03Practice") : nullptr;
			if (!Save::Compatible(doc) || (saved && saved->NextSiblingElement("AG03Practice")))
				return Pause(player, "Unknown save. Wall progress left untouched.");
			if (saved) room.InsertEndChild(saved->DeepClone(&room));
			else room.InsertEndChild(room.NewElement("AG03Practice"));
		} else if (room.Parse(lane.xml.c_str()) != tinyxml2::XML_SUCCESS || !room.RootElement()) {
			return Pause(player, "Use /wall to reload your last catch.");
		}
		auto& state = *room.RootElement();
		const auto previous = [&] {
			return std::array{state.IntAttribute("pile"), state.IntAttribute("misses"),
				state.IntAttribute("catches"), state.IntAttribute("cart"), state.IntAttribute("done")};
		};
		const auto before = previous();
		Pilot::Room input{state, action, false, false, Now()};
		auto view = Pilot::Wall(input);
		if (view.invalid) return Pause(player, "Invalid wall checkpoint. Save left untouched.");
		if (state.IntAttribute("build") && !state.Int64Attribute("charge")) {
			// Crossing the build line commits the choice. The following 2.5s
			// are free to recenter. A timely second build can save the cart.
			const auto web = state.Int64Attribute("web");
			input.action = web > input.now + 2500 ? "through-web" : "charge";
			view = Pilot::Wall(input);
			if (view.invalid) return Pause(player, "Use /wall to resume.");
		}
		if (previous() != before && !character->SavePilotCheckpoint(state))
			return Pause(player, "Checkpoint could not be saved. Reconnect before retrying.");
		if (state.IntAttribute("done"))
			return Pause(player, state.IntAttribute("cart") == 2 ? "Wall open! Cart rescued. Practice complete." :
				"Wall open! Practice complete.");
		tinyxml2::XMLPrinter printer(nullptr, true);
		room.Print(&printer);
		lane.xml = printer.CStr();
		++lane.revision;
		player->SetVar(Key, lane);
		if (!view.message.empty()) Tell(player, view.message);
		const auto ms = view.deadline ? std::max<int64_t>(1, view.deadline - input.now) : 0;
		const bool charging = state.Int64Attribute("charge") != 0;
		Cue(player, (!lane.centered && !charging ? "Return to center. " : "") + Prompt(state),
			ms ? static_cast<int>(ms) : 5500);
		if (!ms) return;
		player->AddCallbackTimer(static_cast<float>(ms) / 1000.f, [id = player->GetObjectID(), revision = lane.revision] {
			auto* actor = Game::entityManager->GetEntity(id);
			if (!actor) return;
			const auto& current = actor->GetVar<Lane>(Key);
			if (current.revision != revision || current.xml.empty()) return;
			if (!Eligible(actor)) return Pause(actor, "Practice paused. Use /wall to resume.");
			Step(actor, current, {});
		});
	}

	inline void OnMove(Entity* player, const PositionUpdate& update) {
		const auto& active = player->GetVar<Lane>(Key);
		if (active.xml.empty()) return;
		if (!Eligible(player)) return Pause(player, "Practice paused. Use /wall to resume.");
		const auto delta = update.position - active.origin;
		const auto side = delta.x * active.right.x + delta.z * active.right.z;
		const auto ahead = delta.x * active.forward.x + delta.z * active.forward.z;
		const auto distance = std::max(std::abs(side), std::abs(ahead));
		if (distance > 24.f || std::abs(delta.y) > 12.f || update.onRail)
			return Pause(player, "Left the practice lane. Use /wall to resume.");
		if (!update.onGround) return;
		if (!active.centered) {
			if (distance < 2.5f) {
				auto lane = active;
				lane.centered = true;
				player->SetVar(Key, lane);
				Tell(player, "Center.");
			}
			return;
		}
		if (distance < 5.f) return;
		tinyxml2::XMLDocument doc;
		if (doc.Parse(active.xml.c_str()) != tinyxml2::XML_SUCCESS || !doc.RootElement()) return;
		const auto& s = *doc.RootElement();
		const auto now = Now();
		const bool lateral = std::abs(side) > std::abs(ahead);
		const bool left = side < 0;
		std::string_view action;
		if (s.Int64Attribute("charge")) {
			// A held direction cannot pre-open a catch during the windup.
			if (s.Int64Attribute("charge") > now) {
				auto lane = active;
				lane.centered = false;
				player->SetVar(Key, lane);
				return;
			}
			if (s.IntAttribute("build") && lateral) action = left ? "left" : "right";
		} else if (!lateral && ahead < 0 && s.Int64Attribute("web")) action = "cut";
		else if (s.Int64Attribute("exposed")) {
			if (lateral) action = left ? "left" : "right";
		} else if (s.IntAttribute("catches") == 3) {
			if (!lateral && ahead > 0) action = "latch";
		} else if (!s.IntAttribute("pile")) {
			if (lateral) action = left ? "lure-left" : "lure-right";
			else if (ahead < 0) action = "sidestep";
		} else if (lateral) action = left ? "barricade" : "bouncer";
		else if (ahead > 0) action = "pickup";
		auto lane = active;
		lane.centered = false;
		Step(player, lane, action);
	}

	inline void CommandHandler(Entity* player, const SystemAddress&, const std::string args) {
		if (!player || !player->GetCharacter()) return;
		if (args == "off") return Pause(player, "Paused. Use /wall to resume.");
		if (!Eligible(player)) return Tell(player, "Join a faction and find flat ground in Avant Gardens.");
		if (!args.empty()) return Tell(player, "Use /wall to center the lane or /wall off to leave.");
		LivePilot::Pause(player);
		Lane lane;
		lane.origin = player->GetPosition();
		lane.right = QuatUtils::Right(player->GetRotation());
		lane.forward = QuatUtils::Forward(player->GetRotation());
		lane.revision = player->GetVar<Lane>(Key).revision;
		Tell(player, "Practice only. Keep this camera angle. Run five units in a direction and return here after each move.");
		Step(player, lane, "resume");
	}

	inline void Register() {
		if (!Game::config || Game::config->GetValue("plus_wall") != "1") return;
		SlashCommandHandler::RegisterCommand({
			.help = "Hold the wall in Avant Gardens",
			.info = "Use /wall on flat ground after joining a faction. Follow the movement cues. /wall off pauses.",
			.aliases = {"wall"},
			.handle = CommandHandler,
			.requiredLevel = eGameMasterLevel::CIVILIAN
		});
		if (Game::server->GetZoneID() == 1100) Entity::OnPlayerPositionUpdate.AddObserver(OnMove);
	}
}
