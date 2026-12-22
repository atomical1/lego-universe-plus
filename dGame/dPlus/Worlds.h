#pragma once

#include <cstdint>
#include <string>

class Entity;
namespace tinyxml2 { class XMLDocument; class XMLElement; }

namespace Plus::Worlds {
	constexpr unsigned Port = 1604, Sector = 1602, Nimbus = 1200, Clone = 62004;
	struct Grant {
		int score = 0, coins = 0, tokens = 0, item = 0;
		int rank = 0, book = 0;
		std::string reason;
	};
	bool Enabled();
	bool Destination();
	bool Stage(tinyxml2::XMLDocument& doc, Entity* player, const tinyxml2::XMLElement& event, Grant& grant);
	void Register();
}
