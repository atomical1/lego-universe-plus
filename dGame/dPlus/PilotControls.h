#pragma once

#include "Pilot.h"
#include <algorithm>
#include <string>
#include <string_view>
#include <utility>

namespace Plus::Pilot {
	inline std::string Controls(const View& v) {
		static constexpr std::pair<std::string_view, std::string_view> captions[] = {
			{"a", "Load A"}, {"b", "Load B"}, {"both", "Both loads"},
			{"all", "Ferry all"}, {"half", "Ferry two"}, {"block", "Carry block"},
			{"brace", "Build brace"}, {"east", "Go east"}, {"west", "Go west"},
			{"flood", "Fill tank"}, {"lower", "Lower crate"}, {"pickup", "Gather"},
			{"pontoon", "Fit pontoon"}, {"practice", "Scout deck"},
			{"reinforce", "Reinforce"}, {"release", "Release"}, {"ride", "Ride loop"},
			{"roof", "Roof inspect"}, {"test", "Test cart"}, {"untangle", "Free hook"},
			{"bait-left", "Bait left"}, {"bait-right", "Bait right"}, {"bait-wall", "Bait wall"},
			{"bell", "Ring bell"}, {"brick", "Pull brick"}, {"cart", "Roll cart"},
			{"copy", "Use replica"}, {"crank", "Turn crank"}, {"decoy", "Send decoy"},
			{"dismantle", "Recover"}, {"distract", "Swap statue"}, {"float", "Use barrels"},
			{"junction", "Build joint"}, {"latch", "Lift latch"}, {"launch", "Float statue"},
			{"place", "Place statue"}, {"step", "Build step"}, {"winch", "Use winch"}
		};
		constexpr const char* directions[] = {"Left", "Right", "Forward", "Back", "Jump"};
		std::string result;
		for (size_t i = 0; i < std::min(v.choices.size(), size_t{5}); ++i) {
			const auto& choice = v.choices[i];
			std::string caption = choice.label;
			for (const auto& [id, text] : captions)
				if (id == choice.id) { caption = text; break; }
			if (!result.empty()) result += " | ";
			result += directions[v.choices.size() == 1 ? 2 : i];
			result += ": " + caption;
		}
		return result;
	}
}
