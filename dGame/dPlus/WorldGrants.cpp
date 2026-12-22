#include "Worlds.h"
#include "Vouchers.h"
#include "EntityManager.h"
#include "Database.h"
#include "InventoryComponent.h"
#include "LevelProgressionComponent.h"
#include "Preconditions.h"
#include "Loot.h"
#include "Rewards.h"
#include "Checkpoints.h"
#include "SaveSection.h"
#include "Travel.h"
#include "Character.h"
#include "Entity.h"
#include "Game.h"
#include "dConfig.h"
#include "dServer.h"
#include "dZoneManager.h"
#include "ePlayerFlag.h"
#include "BinaryPathFinder.h"
#include <filesystem>
#include <string_view>

namespace Plus::Worlds {
	bool Enabled() {
		return Game::config && Game::config->GetValue("plus_worlds") == "1" &&
			Game::config->GetValue("database_type") == "sqlite";
	}

	bool Destination() {
		if (!Game::server || !Game::zoneManager) return false;
		const auto zone = Game::server->GetZoneID();
		return (zone == Port || zone == Sector) && Game::zoneManager->GetZoneID().GetCloneID() == Clone;
	}

	static Manifest Maps() {
		auto ready = [](unsigned map) {
			return Game::zoneManager->CheckIfAccessibleZone(map) &&
				std::filesystem::is_regular_file(BinaryPathFinder::GetBinaryDir() / "navmeshes" / (std::to_string(map) + ".bin"));
		};
		return {{"NS", {Nimbus, "station", "1.10.64-ns", ready(Nimbus)}},
			{"PP", {Port, "dock", "1.10.64-port-1", ready(Port)}},
			{"S6", {Sector, "turnout", "1.10.64-rail-1", ready(Sector)}}};
	}

	// LOTs and achievement preconditions from the 1.10.64 faction sets.
	// A rank book's use skill teaches the achievement needed to equip its gear.
	static bool Fit(tinyxml2::XMLDocument& doc, Entity* player, const tinyxml2::XMLElement& request, Grant& grant) {
		constexpr std::string_view slots[]{"head", "chest", "legs", "weapon", "offhand", "back"};
		struct Set {
			int rank, level, zone, vendor;
			ePlayerFlag faction;
			unsigned prior, learned, book, items[6];
			const char* name;
		};
		constexpr Set sets[]{
			{2,15,Nimbus,6631,ePlayerFlag::SENTINEL_FACTION,121,87,9972,{7359,7368,7380,7392,7403,8456},"Knight"},
			{3,30,1900,13376,ePlayerFlag::SENTINEL_FACTION,87,88,9973,{7360,7369,7381,7393,7404,7409},"Knight"},
			{2,15,Nimbus,6633,ePlayerFlag::ASSEMBLY_FACTION,117,81,9968,{7363,7371,7383,7395,7405,8462},"Engineer"},
			{3,30,1900,13380,ePlayerFlag::ASSEMBLY_FACTION,81,82,9969,{7364,7372,7384,7396,7406,7417},"Engineer"}
		};
		const auto* choice = request.Attribute("choice");
		auto* character = player->GetCharacter();
		auto* inventory = player->GetComponent<InventoryComponent>();
		auto* progress = player->GetComponent<LevelProgressionComponent>();
		if (!choice || !inventory || !progress || player->GetIsDead() || !Game::entityManager) return false;
		const auto rank = request.IntAttribute("rank");
		const auto* ledger = Save::Section(doc)->FirstChildElement("rewards");
		if (!ledger || !ledger->Attribute(rank == 2 ? "voucher2" : "voucher3", "pending")) return false;
		for (const auto& kit : sets) {
			if (rank != kit.rank || kit.zone != Game::server->GetZoneID() ||
				!character->GetPlayerFlag(kit.faction) || progress->GetLevel() < static_cast<unsigned>(kit.level)) continue;
			bool close = false;
			for (auto* vendor : Game::entityManager->GetEntitiesByLOT(kit.vendor))
				if (vendor && NiPoint3::Distance(player->GetPosition(), vendor->GetPosition()) <= 12.f) close = true;
			if (!close || !Preconditions::Check(player, kit.prior)) return false;
			unsigned item = 0;
			for (size_t i = 0; i < std::size(slots); ++i) if (slots[i] == choice) item = kit.items[i];
			if (!item || inventory->GetLotCount(item)) return false;
			bool hasBook = inventory->GetLotCount(kit.book) || Preconditions::Check(player, kit.learned);
			for (const auto& letter : Database::Get()->GetMailForPlayer(character->GetID(), 65535)) {
				if (!letter.itemCount) continue;
				if (letter.itemLOT == item) return false;
				if (letter.itemLOT == kit.book) hasBook = true;
			}
			Loot::Return parcel{{item, 1}};
			if (!hasBook) parcel[kit.book] = 1;
			const Fitting fitting{kit.rank, item, kit.book, kit.level, static_cast<int>(progress->GetLevel()),
				true, true, false, false, inventory->HasSpaceForLoot(parcel), hasBook};
			if (ReserveFitting(doc, fitting) != Settlement::Staged) return false;
			grant.rank = rank;
			grant.item = item;
			grant.book = hasBook ? 0 : kit.book;
			grant.reason = std::string(kit.name) + " rank " + std::to_string(rank) + " " + choice;
			return true;
		}
		return false;
	}

	// The only inputs here are private server events. No client-provided key,
	// amount, LOT, practice result or arrival can generate an award.
	bool Stage(tinyxml2::XMLDocument& doc, Entity* player, const tinyxml2::XMLElement& event, Grant& grant) {
		if (!Enabled() || !player || !player->GetCharacter() || !Save::Compatible(doc)) return false;
		const bool joined = player->GetCharacter()->GetPlayerFlag(ePlayerFlag::JOINED_A_FACTION);
		const auto zone = Game::server->GetZoneID();
		const std::string_view key = event.Name();
		auto* plus = Save::Section(doc);
		if (key == "flight") {
			const auto id = event.Unsigned64Attribute("id");
			if (!id) return false;
			const std::string here = zone == Nimbus ? "NS" : zone == Port ? "PP" : "S6";
			if (zone != Nimbus && !Destination()) return false;
			if (event.BoolAttribute("resolve")) {
				auto* pending = plus->FirstChildElement("trip");
				auto* to = pending ? pending->FirstChildElement("destination") : nullptr;
				const bool arrived = to && to->UnsignedAttribute("map") == zone;
				return ResolveTrip(doc, Maps(), id, arrived) == here;
			}
			const auto target = event.UnsignedAttribute("map");
			if (target != Nimbus && target != Port && target != Sector) return false;
			return StageTrip(doc, Maps(), here, target == Nimbus ? "NS" : target == Port ? "PP" : "S6",
				joined || target == Nimbus, id);
		}
		if (!joined) return false;
		if (key == "plusFittingRequest") return Fit(doc, player, event, grant);
		auto* previous = plus->FirstChildElement(event.Name());
		const auto changed = [&](const char* field, int value) {
			return event.IntAttribute(field) == value && (!previous || previous->IntAttribute(field) != value);
		};
		Award award = Award::Enroll;
		if (key == "NS01" && zone == Nimbus) {
			if (changed("group", 3) && event.IntAttribute("stations") == 15) award = Award::NS01;
		} else if (!Destination()) return false;
		else if (zone == Port && key == "PP02") {
			if (changed("landed", 1)) award = Award::PP02Open;
			else if (changed("delivered", 4)) award = Award::PP02Clear;
		} else if (zone == Sector && key == "S602Yard") {
			if (changed("braced", 1) && Apply(doc, Event::BraceTurnout, true) != Result::Saved) return false;
			if (changed("sensor", 1)) {
				if (Apply(doc, Event::FarSensor, true) != Result::Opening) return false;
				award = Award::S602Open;
			}
			const int before = previous ? previous->IntAttribute("loads") : 0;
			const int after = event.IntAttribute("loads");
			if ((after & before) != before) return false;
			for (int bit : {1, 2}) if ((after & ~before) & bit) {
				const auto result = Apply(doc, bit == 1 ? Event::DeliverA : Event::DeliverB, true);
				if (result == Result::Chapter) award = Award::S602Clear;
				else if (result != Result::Saved) return false;
			}
		} else if (zone == Port && key == "PPStatue") {
			if (changed("cargo", 3)) award = Award::PPFinal;
		} else if (zone == Sector && key == "S6Drill") {
			if (changed("cabin", 3) && event.IntAttribute("seams") == 3) award = Award::S6Final;
		} else return false;
		if (award == Award::Enroll) return true;
		auto* ledger = plus->FirstChildElement("rewards");
		if (!ledger && StageReward(doc, Award::Enroll) != Settlement::Staged) return false;
		ledger = plus->FirstChildElement("rewards");
		const auto status = StageReward(doc, award);
		if (status == Settlement::Duplicate) return true;
		if (status != Settlement::Staged) return false;
		auto* receipt = ledger->LastChildElement();
		grant.reason = receipt->Name();
		grant.score = receipt->IntAttribute("topUp") + receipt->IntAttribute("catchUp");
		grant.coins = receipt->IntAttribute("coins");
		grant.tokens = receipt->IntAttribute("tokens");
		// The supplied client has no wind-up drill pet. Keep that entitlement
		// pending and send an existing model as a separate first-clear souvenir.
		if (award == Award::PPFinal) grant.item = 11632;
		if (award == Award::S6Final) grant.item = 12505;
		if (grant.item) receipt->SetAttribute("modelMailed", grant.item);
		if (grant.tokens) receipt->SetAttribute("tokensMailed", grant.tokens);
		return true;
	}
}
