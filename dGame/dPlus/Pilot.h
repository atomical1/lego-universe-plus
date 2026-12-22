#pragma once

#include "Checkpoints.h"
#include "tinyxml2.h"
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace Plus::Pilot {
	// The dispatcher owns the profile, mode, clock and save transaction.
	// Rooms see only their own checkpoint and emit trusted observations.
	struct Room {
		tinyxml2::XMLElement& state;
		std::string_view action; // empty for timer ticks, resume after a route change
		bool veteran;
		bool assist;
		std::int64_t now;
	};

	struct Choice {
		std::string id, label;
	};

	struct View {
		std::string title, clue, message;
		std::vector<Choice> choices;
		std::vector<std::string> awards;
		std::int64_t deadline = 0;
		bool invalid = false;
		std::vector<Plus::Event> freight;
	};

	View Concert(Room& r);
	View Wall(Room& r);
	View Crane(Room& r);
	View FreightYard(Room& r);
	View Statue(Room& r);
	View Drill(Room& r);
}
