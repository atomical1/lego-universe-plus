#pragma once
#include "tinyxml2.h"

namespace Plus::Save {
	inline constexpr const char* Schema = "1";
	inline constexpr const char* Rules = "1.0";

	inline bool Compatible(const tinyxml2::XMLDocument& doc) {
		const auto* root = doc.FirstChildElement("obj");
		if (!root || doc.RootElement() != root || root->NextSiblingElement() ||
			!root->FirstChildElement("char") || root->FirstChildElement("char")->NextSiblingElement("char")) return false;
		const auto* plus = root->FirstChildElement("plus");
		return !plus || (!plus->NextSiblingElement("plus") && plus->Attribute("schema", Schema) &&
			plus->Attribute("rules", Rules));
	}

	// Only called for a verified document and a transition that changes state.
	inline tinyxml2::XMLElement* Section(tinyxml2::XMLDocument& doc) {
		auto* plus = doc.RootElement()->FirstChildElement("plus");
		if (!plus) {
			plus = doc.RootElement()->InsertNewChildElement("plus");
			plus->SetAttribute("schema", Schema);
			plus->SetAttribute("rules", Rules);
		}
		return plus;
	}
}
