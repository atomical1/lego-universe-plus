#pragma once

#include "Rewards.h"
#include "SaveSection.h"

namespace Plus {
	// Trusted vendor snapshot. Never accept client-supplied eligibility flags.
	struct Fitting {
		int rank;
		unsigned item, book;
		int requiredLevel, playerLevel;
		bool ownedKit, sameFaction, valiant, alreadyOwned, space, hasBook;
	};

	// A durable reservation is one delivery request. A retry must reconcile
	// that request against the character's inventory and mail before delivery.
	inline Settlement ReserveFitting(tinyxml2::XMLDocument& doc, const Fitting& choice) {
		if (!Save::Compatible(doc) || (choice.rank != 2 && choice.rank != 3)) return Settlement::Invalid;
		auto* plus = doc.RootElement()->FirstChildElement("plus");
		auto* ledger = plus ? plus->FirstChildElement("rewards") : nullptr;
		if (!ledger || ledger->NextSiblingElement("rewards")) return Settlement::Invalid;
		const char* key = choice.rank == 2 ? "voucher2" : "voucher3";
		const char* receipt = choice.rank == 2 ? "fitting2" : "fitting3";
		if (ledger->FirstChildElement(receipt)) return Settlement::Duplicate;
		if (!ledger->Attribute(key, "pending") || !choice.item || (!choice.hasBook && !choice.book) ||
			choice.requiredLevel < 1 || choice.playerLevel < choice.requiredLevel || choice.playerLevel > 45 ||
			!choice.ownedKit || !choice.sameFaction || choice.valiant || choice.alreadyOwned || !choice.space)
			return Settlement::Invalid;
		const auto* other = ledger->FirstChildElement(choice.rank == 2 ? "fitting3" : "fitting2");
		if (other && other->UnsignedAttribute("item") == choice.item) return Settlement::Invalid;
		auto* claim = ledger->InsertNewChildElement(receipt);
		claim->SetAttribute("item", choice.item);
		claim->SetAttribute("book", choice.hasBook ? 0u : choice.book);
		ledger->SetAttribute(key, "reserved");
		return Settlement::Staged;
	}

	// Confirm only an exact, server-observed delivery. A missing item, a
	// simultaneous mail and bag copy or an absent book requires reconciliation.
	struct Delivery {
		int rank;
		unsigned item, book;
		int inInventory, inMail;
	};
	inline Settlement ConfirmFitting(tinyxml2::XMLDocument& doc, const Delivery& observed) {
		if (!Save::Compatible(doc) || (observed.rank != 2 && observed.rank != 3)) return Settlement::Invalid;
		auto* plus = doc.RootElement()->FirstChildElement("plus");
		auto* ledger = plus ? plus->FirstChildElement("rewards") : nullptr;
		if (!ledger || ledger->NextSiblingElement("rewards")) return Settlement::Invalid;
		const char* key = observed.rank == 2 ? "voucher2" : "voucher3";
		const char* receipt = observed.rank == 2 ? "fitting2" : "fitting3";
		const auto* claim = ledger->FirstChildElement(receipt);
		if (!claim || claim->NextSiblingElement(receipt) || !observed.item ||
			claim->UnsignedAttribute("item") != observed.item) return Settlement::Invalid;
		if (ledger->Attribute(key, "delivered")) return Settlement::Duplicate;
		if (!ledger->Attribute(key, "reserved") || !claim->Attribute("book") ||
			claim->UnsignedAttribute("book") != observed.book ||
			!((observed.inInventory == 1 && observed.inMail == 0) ||
			  (observed.inInventory == 0 && observed.inMail == 1))) return Settlement::Invalid;
		ledger->SetAttribute(key, "delivered");
		return Settlement::Staged;
	}
}
