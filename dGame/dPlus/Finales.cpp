#include "Pilot.h"

#include <algorithm>
#include <charconv>
#include <limits>

namespace Plus::Pilot {
	namespace {
		using Time = std::int64_t;
		constexpr Time Tide = 25000, Departure = 150000;
		constexpr Time Warning = 2000, Impact = Warning + 3000, NextPass = Impact + 7000;

		// Require the full checkpoint once initialized. TinyXML's numeric queries also
		// accept partial integers, which could turn a damaged checkpoint into a win.
		template<typename T>
		bool Read(const Room& room, const char* key, T& value, Time low, Time high) {
			const char* raw = room.state.Attribute(key);
			if (!raw) return false;
			const auto* end = raw + std::char_traits<char>::length(raw);
			const auto result = std::from_chars(raw, end, value);
			return result.ec == std::errc{} && result.ptr == end && value >= low && value <= high;
		}

		bool Offered(const View& view, std::string_view action) {
			return std::any_of(view.choices.begin(), view.choices.end(),
				[action](const Choice& c) { return c.id == action; });
		}

		View Invalid() {
			View view;
			view.invalid = true;
			return view;
		}

		enum Method { Undecided, Winch, Float, Copy };
		enum Cargo { Deck, Ready, Ashore, Placed };
		struct Dock {
			int route = Undecided, builds = 0, energy = 3, cargo = Deck;
			Time ship = -1, crank = -1;
			int decoy = -1; // tide number, not a permanent inspection pass

			bool Load(const Room& r) {
				if (!r.state.FirstAttribute()) return true;
				return Read(r, "route", route, Undecided, Copy) && Read(r, "builds", builds, 0, 2) &&
					Read(r, "energy", energy, 0, 4) && Read(r, "cargo", cargo, Deck, Placed) &&
					Read(r, "ship", ship, -1, r.now) && Read(r, "crank", crank, -1, r.now) &&
					Read(r, "decoy", decoy, -1, 5) && (route || !builds) &&
					(cargo == Deck || builds == 2) && (ship >= 0 || cargo != Ready) &&
					(cargo < Ashore || ship == -1) &&
					(crank == -1 || (route == Winch && builds == 2 && cargo == Deck && ship >= 0 &&
						crank >= ship && crank - ship < Departure && ((crank - ship) / Tide) % 2 == 0)) &&
					(decoy == -1 || (r.veteran && ship >= 0 && cargo == Ready && decoy <= (r.now - ship) / Tide));
			}

			void Save(tinyxml2::XMLElement& state) const {
				state.SetAttribute("route", route);
				state.SetAttribute("builds", builds);
				state.SetAttribute("energy", energy);
				state.SetAttribute("cargo", cargo);
				state.SetAttribute("ship", ship);
				state.SetAttribute("crank", crank);
				state.SetAttribute("decoy", decoy);
			}
		};

		View DescribeDock(const Dock& d, const Room& r) {
			View v;
			v.title = "The original copy";
			auto& options = v.choices;
			if (d.cargo == Placed) {
				v.clue = "Statue restored. The clerk has issued a citation to the fish.";
			} else if (d.cargo == Ashore) {
				v.clue = "The real statue is ashore. Match the fish on its base to the quay plinth.";
				options.push_back({"place", "Set the statue on the plinth"});
			} else if (d.ship < 0) {
				v.clue = "A fish is stamped on the empty plinth, the barrel and the mold. Bring the original home before the ship leaves in 150s.";
				options.push_back({"bell", "Ring the ship's bell"});
			} else {
				const auto tide = (r.now - d.ship) / Tide;
				const bool high = tide % 2 != 0;
				const auto change = d.ship + (tide + 1) * Tide;
				const bool warning = change - r.now <= 5000;
				v.deadline = warning ? change : change - 5000;
				v.clue = high ? "High tide. " : "Low tide. ";
				if (warning) v.clue += tide == 5 ? "Last call! " : "Buoy flashing! Tide turning. ";
				v.clue += "Ship leaves in " + std::to_string((d.ship + Departure - r.now + 999) / 1000) + "s. ";
				if (d.cargo == Ready) {
					v.clue += "Take the original to the quay. ";
					if (r.veteran && d.decoy != tide) {
						v.clue += high ? "Inspection at EAST." : "Inspection at WEST.";
						options.push_back({"decoy", "Send a decoy to inspection"});
					}
					options.push_back({"east", "East gangway"});
					options.push_back({"west", "West gangway"});
				} else if (!d.route) {
					v.clue += "Choose your escape. Each needs two builds.";
					options = {{"winch", "Crane at low tide"}, {"float", "Barrels at high tide"}, {"copy", "Replica at any tide"}};
				} else if (d.crank >= 0) {
					v.clue += "Crane turning. Can the hook clear the water in time?";
					v.deadline = std::min(v.deadline, d.crank + (r.assist ? 3000 : 6000));
				} else {
					if (d.builds < 2) {
						constexpr const char* Parts[][2] = {{"", ""}, {"crane footing", "winch"},
							{"barrel raft", "sling"}, {"fish mold", "handcart"}};
						v.clue += std::to_string(d.builds) + "/2 built. " + std::to_string(d.energy) + " Imagination.";
						if (d.energy >= 2) options.push_back({"build", std::string("Build ") + Parts[d.route][d.builds] + " (-2)"});
						if (d.energy < 4) options.push_back({"pickup", d.energy == 3 ? "Gather sparks (+1)" : "Gather sparks (+2)"});
					} else if (d.route == Copy) {
						v.clue += "The clerk counts statues. He never checks the bottoms.";
						options.push_back({"distract", "Swap in a replica and wheel away the original"});
					} else if (d.route == Winch) {
						if (high) v.clue += "Footing underwater. Wait for low tide or switch plans.";
						else {
							if (change - r.now < (r.assist ? 3000 : 6000)) v.clue += "Too late to lift before the tide turns.";
							else v.clue += "Lift the statue before the tide turns.";
							options.push_back({"crank", r.assist ? "Turn fast winch (3s)" : "Turn manual crank (6s)"});
						}
					} else if (high) options.push_back({"launch", "Float the statue off deck"});
					else v.clue += "Barrels beached. Wait for high tide or switch plans.";
					options.push_back({"dismantle", "Recover bricks and change plan"});
				}
			}
			return v;
		}

		enum Rail { None, Left, Right, Outer };
		constexpr const char* Tracks[] = {"", "left seam", "right seam", "outer wall"};
		struct Pit {
			int seams = 0, cabin = 0, energy = 2;
			int last = None, rail = None, queued = None;
			Time pass = -1;

			bool Load(const Room& r) {
				if (!r.state.FirstAttribute()) return true;
				return Read(r, "seams", seams, 0, 3) && Read(r, "cabin", cabin, 0, 3) &&
					Read(r, "energy", energy, 0, 2) && energy != 1 && Read(r, "last", last, None, Outer) &&
					Read(r, "rail", rail, None, Outer) && Read(r, "queued", queued, None, Outer) &&
					Read(r, "pass", pass, -1, r.now) && (!cabin || seams == 3) &&
					(pass < 0 ? !rail && !queued : rail && last && seams != 3) &&
					(!queued || r.now >= pass + Impact);
			}

			void Save(tinyxml2::XMLElement& state) const {
				state.SetAttribute("seams", seams);
				state.SetAttribute("cabin", cabin);
				state.SetAttribute("energy", energy);
				state.SetAttribute("last", last);
				state.SetAttribute("rail", rail);
				state.SetAttribute("queued", queued);
				state.SetAttribute("pass", pass);
			}

			void Aim(int bait, Time start, bool veteran) {
				pass = start;
				queued = None;
				rail = veteran && bait == last ? (last == Outer ? Left : Outer) : bait;
				last = rail; // the stripe, even if the player later throws the turnout
			}

			int Turnout() const {
				if (rail == Outer) return seams == Left ? Right : Left;
				return rail == Left ? Right : Left;
			}
		};

		View DescribePit(const Pit& p, const Room& r) {
			View v;
			v.title = "End of the line";
			if (p.seams == 3) {
				constexpr const char* Hints[] = {"Both seams cracked. Two loose plates make a fine step.",
					"Climb the new step to the cabin.", "One loose brick keeps the drill spinning.",
					"The drill falls silent. For the first time in years the Foreman can hear his own whistle."};
				v.clue = Hints[p.cabin];
				if (p.cabin == 0) v.choices.push_back({"step", "Build a step from the plates"});
				if (p.cabin == 1) v.choices.push_back({"latch", "Lift the cabin latch"});
				if (p.cabin == 2) v.choices.push_back({"brick", "Pull the power brick"});
				return v;
			}
			v.clue = p.seams == Left ? "Right seam intact. " : p.seams == Right ? "Left seam intact. " : "Crack both seams. ";
			if (p.pass < 0 || r.now >= p.pass + Impact) {
				if (p.pass >= 0) {
					v.deadline = p.pass + NextPass;
					v.clue += "Reposition. ";
					if (p.queued) v.clue += std::string("Next bait at ") + Tracks[p.queued] + ". ";
				}
				if (r.veteran && p.last) v.clue += std::string("Foreman avoids the ") + Tracks[p.last] + ". ";
				v.clue += std::to_string(p.energy) + " Imagination.";
				v.choices = {{"bait-left", "Bait left"}, {"bait-right", "Bait right"}, {"bait-wall", "Bait outer wall"}};
				if (!p.energy) v.choices.push_back({"pickup", "Gather sparks (+2)"});
			} else if (r.now < p.pass + Warning) {
				v.deadline = p.pass + Warning;
				v.clue += std::string("Striped rail points to ") + Tracks[p.rail] + ".";
				if (p.rail == p.last) {
					const std::string target = Tracks[p.Turnout()];
					if (p.energy) v.choices.push_back({"junction", "Build junction to " + target + " (-2)"});
					if (r.assist) v.choices.push_back({"cart", "Roll cart to divert to " + target});
				}
			} else {
				v.deadline = p.pass + Impact;
				v.clue += std::string("Drill charging toward the ") + Tracks[p.rail] + ". Stand clear!";
			}
			return v;
		}
	}

	View Statue(Room& r) {
		Dock d;
		if (r.now < 0 || r.now > std::numeric_limits<Time>::max() - Departure || !d.Load(r)) return Invalid();
		std::string note;
		const auto action = r.action;
		if (d.ship >= 0 && (action == "resume" || r.now >= d.ship + Departure)) {
			d.ship = d.crank = d.decoy = -1;
			d.cargo = Deck;
			d.builds = std::min(d.builds, 1);
			d.energy = 3;
			note = "The ship sailed. Recall it at the bell. Your plan and first build stay here.";
		}
		if (d.decoy >= 0 && d.decoy != (r.now - d.ship) / Tide) d.decoy = -1;
		if (d.crank >= 0 && r.now >= d.crank + (r.assist ? 3000 : 6000)) {
			const auto finish = d.crank + (r.assist ? 3000 : 6000);
			const auto flood = d.ship + ((d.crank - d.ship) / Tide + 1) * Tide;
			if (finish <= flood) d.cargo = Ready;
			else note = "The rising tide washed the hook loose. Both builds held.";
			d.crank = -1;
		}

		auto view = DescribeDock(d, r);
		if (Offered(view, action)) {
			if (action == "bell") d.ship = r.now;
			else if (action == "winch") d.route = Winch;
			else if (action == "float") d.route = Float;
			else if (action == "copy") d.route = Copy;
			else if (action == "build") { d.energy -= 2; ++d.builds; }
			else if (action == "pickup") d.energy = std::min(4, d.energy + 2);
			else if (action == "dismantle") { d.energy = std::min(4, d.energy + d.builds * 2); d.route = d.builds = 0; }
			else if (action == "crank") d.crank = r.now;
			else if (action == "launch" || action == "distract") d.cargo = Ready;
			else if (action == "decoy") d.decoy = static_cast<int>((r.now - d.ship) / Tide);
			else if (action == "east" || action == "west") {
				const auto tide = (r.now - d.ship) / Tide;
				if (r.veteran && d.decoy != tide && (action == "east") == (tide % 2 == 1)) {
					note = "Caught! The dockmaster sends you back to the deck. Try the other gangway.";
					d.cargo = Deck;
				} else {
					d.ship = d.decoy = -1;
					d.cargo = Ashore;
				}
			} else if (action == "place") d.cargo = Placed;
			view = DescribeDock(d, r);
			if (d.cargo == Placed) {
				view.awards.push_back("PP-final");
				if (r.veteran) view.awards.push_back("PP-final-vet");
			}
		}
		d.Save(r.state);
		view.message = note;
		return view;
	}

	View Drill(Room& r) {
		Pit p;
		if (r.now < 0 || r.now > std::numeric_limits<Time>::max() - NextPass || !p.Load(r)) return Invalid();
		std::string note;
		const auto action = r.action;
		if (action == "resume") {
			p.pass = -1;
			p.rail = p.queued = None;
			p.energy = 2;
		}
		// A delayed tick may cross impact and the queued pass. Each hit is a
		// set operation. Never count the same seam twice or autoplay a third pass.
		while (p.pass >= 0 && r.now >= p.pass + Impact) {
			if (p.rail == Outer) note = "The drill hit the outer wall. Both tracks are reachable again.";
			else if (!(p.seams & p.rail)) {
				p.seams |= p.rail;
				note = "A seam bursts. A plate clatters onto the track.";
			}
			if (p.seams != 3 && r.now < p.pass + NextPass) break;
			if (p.queued && p.seams != 3) p.Aim(p.queued, p.pass + NextPass, r.veteran);
			else { p.pass = -1; p.rail = p.queued = None; }
		}
		auto view = DescribePit(p, r);
		if (Offered(view, action)) {
			if (action == "step" || action == "latch" || action == "brick") ++p.cabin;
			else if (action == "pickup") p.energy = 2;
			else if (action == "junction" || action == "cart") {
				if (action == "junction") p.energy -= 2;
				p.rail = p.Turnout();
			} else {
				const auto bait = action == "bait-left" ? Left : action == "bait-right" ? Right : Outer;
				if (p.pass < 0) p.Aim(bait, r.now, r.veteran);
				else p.queued = bait;
			}
			view = DescribePit(p, r);
			if (p.cabin == 3) {
				view.awards.push_back("S6-final");
				if (r.veteran) view.awards.push_back("S6-final-vet");
			}
		}
		p.Save(r.state);
		view.message = note;
		return view;
	}
}
