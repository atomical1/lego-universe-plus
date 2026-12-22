#pragma once

#include "Pilot.h"
#include <cmath>

namespace Plus::LiveConcert {
	// The four crate managers in nd_nimbus_station_20_concert_b.lvl.
	// Use the areas beside the existing builds. The fifth cue is on the
	// dance floor between the middle two, above the under-stage tunnel.
	struct Pad { float x, z; const char* group; const char* label; const char* action; };
	inline constexpr Pad Pads[] = {
		{317.45f, -574.657f, "CB_1", "1 Circle", "circle"},
		{301.247f, -593.576f, "CB_2", "2 Triangle", "triangle"},
		{294.595f, -619.472f, "CB_3", "3 Square", "square"},
		{297.734f, -641.33f, "CB_4", "4 Star", "star"},
		{306.f, -609.f, nullptr, "Fifth pulse", "grille"}
	};

	inline int Contact(float x, float y, float z) {
		if (!(std::abs(y - 258.6f) < 3.f)) return 0;
		for (int i = 0; i < 5; ++i) {
			const float dx = x - Pads[i].x, dz = z - Pads[i].z;
			if (dx * dx + dz * dz <= 36.f) return i + 1;
		}
		return 0;
	}

	inline std::string_view Instrument(int lot) {
		switch (lot) {
		case 4042: return "restore-circle";   // drums
		case 4039: return "restore-triangle"; // guitar
		case 4041: return "restore-square";   // keys
		case 4040: return "restore-star";     // bass
		default: return {};
		}
	}

	// Standard only. The first two lines start automatically. Finding the
	// middle of the dance floor starts the third. No chat answer can play a note.
	inline Pilot::View Play(tinyxml2::XMLElement& state, std::string_view action) {
		Pilot::Room room{state, action, false, false, 0};
		auto view = Pilot::Concert(room);
		if (view.invalid) return view;
		if (state.IntAttribute("stations") == 15 && !state.IntAttribute("playing") && state.IntAttribute("group") < 2) {
			room.action = "mix";
			auto next = Pilot::Concert(room);
			next.message = view.message;
			return next;
		}
		return view;
	}
}
