#include "Pilot.h"

#include <charconv>

namespace Plus::Pilot {
	namespace {
		// Missing attributes describe an untouched room. Never interpret malformed
		// values as progress (tinyxml2's integer conversion accepts a numeric prefix).
		std::int64_t Read(const Room& r, const char* name, std::int64_t maximum, int initial = 0) {
			const char* raw = r.state.Attribute(name);
			if (!raw) return initial;
			const auto end = raw + std::char_traits<char>::length(raw);
			std::int64_t n = 0;
			const auto result = std::from_chars(raw, end, n);
			if (result.ec != std::errc{} || result.ptr != end || n < 0 || n > maximum) return -1;
			return n;
		}
	}

	View Crane(Room& r) {
		View v;
		v.title = "The crane at Swagger Town";
		auto hook = Read(r, "hook", 1);
		auto ballast = Read(r, "ballast", 2);
		auto water = Read(r, "water", 2);
		auto boom = Read(r, "boom", 3);
		auto landed = Read(r, "landed", 1);
		auto pontoon = Read(r, "pontoon", 1);
		auto delivered = Read(r, "delivered", 4);
		auto frozen = Read(r, "frozen", 1);
		if (hook < 0 || ballast < 0 || water < 0 || boom < 0 || landed < 0 || pontoon < 0 || delivered < 0 || frozen < 0 ||
			(water && ballast != 2) ||
			(ballast && !hook) || (boom && ballast != 2) || (landed && boom != 1) ||
			((pontoon || delivered) && !landed) || delivered % 2 || (frozen && landed)) {
			v.invalid = true;
			return v;
		}

		const auto action = r.action;
		if (frozen) {
			if (action == "resume" || action == "release") r.state.SetAttribute("frozen", frozen = 0);
		} else if (!landed) {
			if (action == "practice") {
				r.state.SetAttribute("frozen", frozen = 1);
			} else if (!hook) {
				if (action == "untangle") {
					r.state.SetAttribute("hook", hook = 1);
					v.message = "The last knot slips free. The hook rises and the whole dock tips.";
				}
			} else if (ballast < 2) {
				if (action == "block" || action == "flood") {
					if (action == "flood") r.state.SetAttribute("water", 2 - ballast);
					ballast = action == "block" ? ballast + 1 : 2;
					r.state.SetAttribute("ballast", ballast);
					v.message = ballast == 2 ? "The dock levels out. The boom can turn." : "One more weight should do it.";
				}
			} else if (action == "east" || action == "west") {
				boom = (boom + (action == "east" ? 1 : 3)) % 4;
				r.state.SetAttribute("boom", boom);
			} else if (action == "lower") {
				if (boom == 1) {
					r.state.SetAttribute("landed", landed = 1);
					v.awards.push_back("PP02-open");
					v.message = "A perfect fit. The striped crate clicks into the pier and the crew brings out the cargo.";
				} else {
					v.message = "The crate swings back up. Match its stripes with the outline on the east pier.";
				}
			}
		} else if (delivered < 4) {
			if (action == "pontoon" && !pontoon && !delivered) {
				r.state.SetAttribute("pontoon", pontoon = 1);
				v.message = "The empty barrels hold. The waterline drops by one mark.";
			} else if (action == "half" || (action == "all" && !delivered)) {
				const int load = action == "half" ? 2 : 4;
				if (load > 3 + pontoon) {
					v.message = "Splash! Four units on a three-unit barge. The crew fishes out the cargo. Try a pontoon or split it.";
				} else {
					delivered += load;
					r.state.SetAttribute("delivered", delivered);
					if (delivered == 4) {
						v.awards.push_back("PP02-clear");
						v.message = "The last bundle hits the second dock. The crew fits a faster winch.";
					} else {
						v.message = "Two units safe on the far shore. The barge returns light.";
					}
				}
			}
		}

		if (frozen) {
			v.clue = "The practice brake holds the crate still. From the deck, the striped outline lies east of the pivot. The warehouse is north.";
			v.choices = {{"release", "Release the brake"}};
		} else if (!hook) {
			v.clue = "The dockmaster hands you his own wanted poster. \"I drew that poster from memory. I'm practically an eyewitness.\" A rope pulls the crate sideways.";
			v.choices = {{"untangle", "Free the hook"}};
		} else if (ballast < 2) {
			v.clue = "Counterweight " + std::to_string(ballast) + "/2. Haul bricks up the stairs or open the tank valve.";
			v.choices = {{"block", "Carry a block (+1)"}, {"flood", "Fill the tank"}};
		} else if (!landed) {
			constexpr const char* marks[] = {"warehouse (north)", "striped pier (east)", "fish stall (south)", "reef (west)"};
			v.clue = std::string("Over the ") + marks[boom] + ". Turn a quarter circle at a time. Where do the stripes line up?";
			v.choices = {{"west", "Turn left"}, {"lower", "Lower crate"}, {"east", "Turn right"}};
		} else if (delivered < 4) {
			v.clue = "Delivered " + std::to_string(delivered) + "/4. The barge holds " + std::to_string(3 + pontoon) + " units.";
			v.choices = {{"half", "Ferry two units"}};
			if (!delivered) {
				v.choices.push_back({"all", "Ferry all four"});
				if (!pontoon) v.choices.push_back({"pontoon", "Fit a pontoon (+1)"});
			}
		} else {
			v.clue = "All four units delivered. Ring the bell for The Original Copy and try the faster winch.";
		}
		if (!landed && !frozen) v.choices.push_back({"practice", "Freeze cargo and scout the deck"});
		return v;
	}

	View FreightYard(Room& r) {
		View v;
		v.title = "Freight that comes back";
		auto survey = Read(r, "survey", 2);
		auto braced = Read(r, "braced", 1);
		auto due = Read(r, "due", INT64_MAX);
		auto sensor = Read(r, "sensor", 1);
		auto reinforced = Read(r, "reinforced", 1);
		auto loads = Read(r, "loads", 3);
		auto imagination = Read(r, "imagination", 4, 4);
		constexpr std::int64_t crossing = 2000;
		if (survey < 0 || braced < 0 || due < 0 || sensor < 0 || reinforced < 0 || loads < 0 || imagination < 0 ||
			(braced && !survey) || (due && (!braced || sensor)) || (sensor && !braced) ||
			((reinforced || loads) && !sensor) || r.now < 0 || r.now > INT64_MAX - crossing || due > r.now + crossing) {
			v.invalid = true;
			return v;
		}

		const auto action = r.action;
		if (action == "resume") {
			// The cart belongs to this instance only. Keep the repaired rail.
			if (due) {
				r.state.DeleteAttribute("due");
				due = 0;
				v.message = "The test cart is back at the turnout. Send it again.";
			}
			imagination = reinforced ? 1 : braced ? 2 : 4;
			r.state.SetAttribute("imagination", imagination);
		} else if (due) {
			if (r.now >= due) {
				r.state.DeleteAttribute("due");
				due = 0;
				r.state.SetAttribute("sensor", sensor = 1);
				v.freight.push_back(Event::FarSensor);
				v.awards.push_back("S602-open");
				v.message = "Ding! The far sensor saw the empty cart. The patched line is open.";
			}
		} else if (!survey) {
			if (action == "roof" || action == "ride") {
				r.state.SetAttribute("survey", survey = action == "roof" ? 1 : 2);
				v.message = survey == 1 ? "From the roof you spot a bent rail feeding the loop." :
					"One lap later, you're back in the saloon. The turnout slipped beneath your wheels.";
			}
		} else if (action == "pickup" && imagination < 4 && !loads && !reinforced && (!braced || sensor)) {
			r.state.SetAttribute("imagination", ++imagination);
		} else if (!braced) {
			if (action == "brace" && imagination >= 2) {
				r.state.SetAttribute("braced", braced = 1);
				r.state.SetAttribute("imagination", imagination -= 2);
				v.freight.push_back(Event::BraceTurnout);
			}
		} else if (!sensor) {
			if (action == "test") r.state.SetAttribute("due", due = r.now + crossing);
		} else if (loads != 3) {
			if (action == "reinforce" && !reinforced && !loads && imagination >= 3) {
				r.state.SetAttribute("reinforced", reinforced = 1);
				r.state.SetAttribute("imagination", imagination -= 3);
			} else {
				const int batch = action == "a" ? 1 : action == "b" ? 2 : action == "both" ? 3 : 0;
				if (batch == 3 && !reinforced && !loads) {
					v.freight.push_back(Event::Derail);
					v.message = "Two loads buckled the rail. The forge returned both. Reinforce the bend or send one at a time.";
				} else if (batch && !(loads & batch)) {
					if (batch & 1) v.freight.push_back(Event::DeliverA);
					if (batch & 2) v.freight.push_back(Event::DeliverB);
					r.state.SetAttribute("loads", loads |= batch);
					if (loads == 3) {
						v.awards.push_back("S602-clear");
						v.message = "Both loads made it. The miner hands you the keys to the heavy cart.";
					} else {
						v.message = "One load banked at the forge. The cart rolls back empty.";
					}
				}
			}
		}

		if (!survey) {
			v.clue = "A miner rolls right back into the saloon. \"Your ore arrived early. Unfortunately, it was yesterday's ore.\" Where did the track shift?";
			v.choices = {{"ride", "Ride the loop"}, {"roof", "Inspect from the roof"}};
		} else if (!braced) {
			v.clue = "Brace the loose turnout. Imagination " + std::to_string(imagination) + "/4.";
			if (imagination >= 2) v.choices.push_back({"brace", "Build the brace (-2)"});
		} else if (due) {
			v.clue = "Empty cart crossing the turnout. Watch the far sensor.";
			v.deadline = due;
		} else if (!sensor) {
			v.clue = "The brace is tight. Only a cart reaching the far sensor proves the repair.";
			v.choices = {{"test", "Send the empty cart"}};
		} else if (!loads) {
			v.clue = "The patch holds one load. Reinforce for two or take two trips. Imagination " + std::to_string(imagination) + "/4.";
			if (reinforced) v.clue = "Reinforced line. Both ore loads can travel together.";
			v.choices = {{"a", "Send load A"}, {"b", "Send load B"}, {"both", "Send both"}};
			if (!reinforced && imagination >= 3) v.choices.push_back({"reinforce", "Reinforce (-3)"});
		} else if (loads == 1 || loads == 2) {
			v.clue = "One load at the forge. Send the remaining ore.";
			v.choices.push_back(loads == 1 ? Choice{"b", "Send load B"} : Choice{"a", "Send load A"});
		} else {
			v.clue = "Two loads delivered. Take the heavy cart into End of the Line to redirect a charge.";
		}
		if (survey && !due && !loads && !reinforced && imagination < 4 && (!braced || sensor))
			v.choices.push_back({"pickup", "Collect Imagination (+1)"});
		return v;
	}
}
