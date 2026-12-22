#include "Rewards.h"
#include "Checkpoints.h"
#include "SaveSection.h"
#include <algorithm>
#include <cstdint>
#include <limits>
#include <string_view>

namespace Plus {
	namespace {
		// Confirmed against packed client 1.10.64 LevelProgressionLookup.
		constexpr int SlotFive = 6420, RankThree = 40870, Cap = 124370;
		enum class Kind { Opening, Chapter, Keepsake, Veteran };
		struct Rule {
			Award event;
			const char* key;
			Kind kind = Kind::Opening;
			const char* parent = nullptr;
			const char* item = nullptr;
		};
		constexpr Rule Rules[] = {
			{Award::NS01, "NS01"}, {Award::AG03, "AG03"}, {Award::RC01, "RC01"},
			{Award::PP02Open, "PP02-open"}, {Award::PP02Clear, "PP02-clear", Kind::Chapter, "PP02-open"},
			{Award::S602Open, "S602-open"}, {Award::S602Clear, "S602-clear", Kind::Chapter, "S602-open"},
			{Award::PPFinal, "PP-final", Kind::Keepsake, nullptr, "cargo-crane"},
			{Award::S6Final, "S6-final", Kind::Keepsake, nullptr, "wind-up-drill-pet"},
			{Award::Cart, "AG03-cart", Kind::Keepsake, "AG03", "model-pack"},
			{Award::NSVeteran, "NS01-vet", Kind::Veteran, "NS01", "skunk-drummer"},
			{Award::AGVeteran, "AG03-vet", Kind::Veteran, "AG03", "shield-appearance"},
			{Award::PPVeteran, "PP-final-vet", Kind::Veteran, "PP-final", "PP-stamp"},
			{Award::S6Veteran, "S6-final-vet", Kind::Veteran, "S6-final", "S6-stamp"}
		};
		const Rule* Find(std::string_view key) {
			for (const auto& r : Rules) if (key == r.key) return &r;
			return nullptr;
		}
	}

	Settlement StageReward(tinyxml2::XMLDocument& doc, std::string_view trustedKey) {
		const auto* rule = Find(trustedKey);
		return rule ? StageReward(doc, rule->event) : Settlement::Invalid;
	}

	Settlement StageReward(tinyxml2::XMLDocument& doc, Award event, int native) {
		if (!Save::Compatible(doc)) return Settlement::Invalid;
		auto* root = doc.RootElement();
		auto* character = root->FirstChildElement("char");
		std::int64_t coins = 0;
		int score = 0;
		if (character->QueryIntAttribute("ls", &score) != tinyxml2::XML_SUCCESS ||
			character->QueryInt64Attribute("cc", &coins) != tinyxml2::XML_SUCCESS ||
			native < 0 || score < native || score > Cap || coins < 0) return Settlement::Invalid;
		auto* plus = root->FirstChildElement("plus");
		auto* ledger = plus ? plus->FirstChildElement("rewards") : nullptr;
		if (ledger && ledger->NextSiblingElement("rewards")) return Settlement::Invalid;
		if (event == Award::Enroll) {
			if (native) return Settlement::Invalid;
			if (ledger) return Settlement::Duplicate;
			ledger = Save::Section(doc)->InsertNewChildElement("rewards");
			ledger->SetAttribute("tokens", 0);
			if (score >= RankThree) ledger->SetAttribute("voucher3", "pending");
			return Settlement::Staged;
		}
		if (!ledger) return Settlement::Invalid;
		const Rule* rule = nullptr;
		for (const auto& r : Rules) if (event == r.event) rule = &r;
		if (!rule) return Settlement::Invalid;
		int openings = 0;
		int tokens = 0;
		if (ledger->QueryIntAttribute("tokens", &tokens) != tinyxml2::XML_SUCCESS ||
			tokens < 0 || tokens > std::numeric_limits<int>::max() - 60) return Settlement::Invalid;
		for (auto* row = ledger->FirstChildElement(); row; row = row->NextSiblingElement()) {
			const std::string_view key = row->Name();
			if (key == "fitting2" || key == "fitting3") {
				if (row->NextSiblingElement(row->Name())) return Settlement::Invalid;
				continue;
			}
			const auto* prior = Find(key);
			if (!prior || row->NextSiblingElement(row->Name())) return Settlement::Invalid;
			if (prior->parent && !ledger->FirstChildElement(prior->parent)) return Settlement::Invalid;
			if (prior->kind == Kind::Opening && row->IntAttribute("order") != ++openings)
				return Settlement::Invalid;
		}
		if (ledger->FirstChildElement(rule->key)) return Settlement::Duplicate;
		if (rule->parent && !ledger->FirstChildElement(rule->parent)) return Settlement::Invalid;
		if (event == Award::S602Open || event == Award::S602Clear) {
			const auto state = ReadFreight(doc);
			if (state != Freight::Clear && (event == Award::S602Clear ||
				(state != Freight::Open && state != Freight::LoadA && state != Freight::LoadB)))
				return Settlement::Invalid;
		}
		const bool opening = rule->kind == Kind::Opening;
		const bool chapter = rule->kind == Kind::Chapter;
		const int budget = chapter ? 6890 : (opening && openings < 2 ? 2125 : 0);
		const int bonus = chapter ? 3000 : 0;
		const int faction = chapter ? 60 : rule->kind == Kind::Veteran ? 10 : (opening && openings >= 2 ? 5 : 0);
		if (coins > std::numeric_limits<std::int64_t>::max() - bonus) return Settlement::Invalid;
		const int topUp = std::min(Cap - score, std::max(0, budget - native));
		const bool second = opening && openings == 1;
		const int catchUp = second ? std::max(0, SlotFive - score - topUp) : 0;
		const int total = score + topUp + catchUp;
		character->SetAttribute("ls", total);
		character->SetAttribute("cc", coins + bonus);
		ledger->SetAttribute("tokens", tokens + faction);
		if (second) {
			ledger->SetAttribute("slot5", true);
			ledger->SetAttribute("voucher2", "pending");
		}
		if (total >= RankThree && !ledger->Attribute("voucher3")) ledger->SetAttribute("voucher3", "pending");
		auto* receipt = ledger->InsertNewChildElement(rule->key);
		receipt->SetAttribute("native", native);
		receipt->SetAttribute("topUp", topUp);
		receipt->SetAttribute("catchUp", catchUp);
		receipt->SetAttribute("tokens", faction);
		receipt->SetAttribute("coins", bonus);
		if (opening) receipt->SetAttribute("order", openings + 1);
		if (rule->item) receipt->SetAttribute("pending", rule->item);
		return Settlement::Staged;
	}
}
