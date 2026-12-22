#pragma once

#include "Character.h"
#include "LivePilot.h"
#include "Worlds.h"
#include "ChatPackets.h"
#include "Entity.h"
#include "Game.h"
#include "dConfig.h"
#include "dServer.h"
#include "ePlayerFlag.h"
#include "SlashCommandHandler.h"
#include <string>

namespace Plus::Board {
	namespace Detail {
		inline bool Enabled(const char* key) {
			return Game::config && Game::config->GetValue(key) == "1";
		}

		inline void Tell(Entity* player, const std::string& text) {
			ChatPackets::SendSystemMessage(player->GetSystemAddress(), "[Route Board] " + text);
		}

		inline void Show(Entity* player, const SystemAddress&, const std::string args) {
			if (!player || !player->GetCharacter()) return;
			if (!args.empty()) {
				Tell(player, "Use /plus to view the route board.");
				return;
			}
			const auto* root = player->GetCharacter()->GetXMLDoc().RootElement();
			const auto* plus = root ? root->FirstChildElement("plus") : nullptr;
			const auto* concert = plus ? plus->FirstChildElement("NS01") : nullptr;
			const auto* wall = plus ? plus->FirstChildElement("AG03Practice") : nullptr;
			const auto zone = Game::server->GetZoneID();
			const bool faction = player->GetCharacter()->GetPlayerFlag(ePlayerFlag::JOINED_A_FACTION);
			if (Enabled("plus_spar")) Tell(player, zone == 1100 ?
				"Try /spar knight or /spar engineer here on flat ground." :
				"Try /spar knight or /spar engineer in Avant Gardens.");
			if (Worlds::Enabled()) {
				if (Worlds::Destination()) Tell(player, "Expedition active. /voyage for directions, /voyage home to return.");
				else Tell(player, faction ? "Nimbus Station | /voyage port or /voyage rail. Check /rewards." :
					"Join a faction to launch expeditions from Nimbus Station.");
			}
			if (Enabled("plus_pilot")) LivePilot::Describe(player);
			if (!faction) Tell(player, "Join a faction for Red Blocks and wall practice.");
			if (Enabled("plus_concert")) {
				const bool complete = concert && concert->IntAttribute("group") == 3;
				Tell(player, complete ? "Nimbus Station | Red Blocks | Complete." :
					concert ? "Nimbus Station | Red Blocks | Resume with /concert." :
					"Nimbus Station | Red Blocks | Start with /concert.");
			}
			if (Enabled("plus_wall")) {
				const bool complete = wall && wall->IntAttribute("done") == 1;
				Tell(player, complete ? "Avant Gardens | Wall practice | Complete." :
					wall ? "Avant Gardens | Wall practice | Resume with /wall." :
					"Avant Gardens | Wall practice | Start with /wall.");
			}
		}
	}

	inline void Register() {
		if (!Detail::Enabled("plus_concert") && !Detail::Enabled("plus_wall") && !Detail::Enabled("plus_spar") && !Detail::Enabled("plus_pilot") && !Worlds::Enabled()) return;
		SlashCommandHandler::RegisterCommand({
			.help = "View the civilian route board",
			.info = "Use /plus to see available jobs and saved progress.",
			.aliases = {"plus"},
			.handle = Detail::Show,
			.requiredLevel = eGameMasterLevel::CIVILIAN
		});
	}
}
