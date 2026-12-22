#include "Pilot.h"
#include "tinyxml2.h"

#include <algorithm>
#include <charconv>
#include <cstdint>
#include <string>
#include <string_view>

namespace Plus::Pilot {
	namespace {
		// A missing field is only valid in a fresh room. Reject partial numbers
		// (including malformed masks) before using them to index a phrase.
		template<typename T>
		bool Read(const tinyxml2::XMLElement& xml, const char* key, T& value, int64_t maxValue) {
			const char* raw = xml.Attribute(key);
			if (!raw) return false;
			const auto end = raw + std::char_traits<char>::length(raw);
			const auto result = std::from_chars(raw, end, value);
			return result.ec == std::errc{} && result.ptr == end && value >= 0 && value <= maxValue;
		}

		constexpr int64_t MaxTime = INT64_MAX - 30000;
		struct Pad {
			const char* id;
			const char* shape;
			const char* instrument;
			const char* sound;
		};
		constexpr Pad Pads[] = {
			{"circle", "Circle", "drums", "Boom! The kick drum shakes a loose tile."},
			{"triangle", "Triangle", "guitar", "Twang! Something squeaks back."},
			{"square", "Square", "keys", "Plink. The grille rattles a beat behind."},
			{"star", "Star", "bass", "Bwommm. A striped tail flicks into the vent."}
		};
		constexpr int Phrases[][4] = {{0, 1, 2, 3}, {3, 2, 0, 1}, {1, 0, 3, 2}};
	}

	View Concert(Room& r) {
		auto& xml = r.state;
		View v;
		v.title = "A fifth part";
		int stations = 0, group = 0, beat = 0, playing = 0, misses = 0, spare = 0;
		int64_t ring = 0;
		const bool readable = !xml.FirstAttribute() ||
			(Read(xml, "stations", stations, 15) && Read(xml, "group", group, 3) &&
			Read(xml, "beat", beat, 3) && Read(xml, "playing", playing, 1) && Read(xml, "misses", misses, 2) &&
			Read(xml, "spare", spare, 1) && Read(xml, "ring", ring, MaxTime));
		const bool needsSpare = r.veteran && (group >= 2 || (group == 1 && playing));
		if (!readable || r.now < 0 || r.now > MaxTime ||
			(stations != 15 && (group || playing || misses)) || (!playing && beat) || (group == 3 && playing) ||
			((r.veteran && playing) != (ring != 0)) || (spare && (!r.veteran || !group)) || (needsSpare && !spare)) {
			v.invalid = true;
			return v;
		}

		const auto action = r.action;
		if (action == "resume" || (ring && ring <= r.now)) {
			if (ring && ring <= r.now) {
				misses = std::min(2, misses + 1);
				v.message = "The beat ring closed. Play just this phrase again.";
			}
			playing = beat = 0;
			ring = 0;
		} else if (group < 3 && !playing) {
			if (action == "echo") {
				v.message = "Five little shadows on the stage. The last one taps back through the floor grille.";
			}
			for (int i = 0; i < 4; ++i) {
				if (action == std::string("restore-") + Pads[i].id) {
					stations |= 1 << i;
					v.message = Pads[i].sound;
				}
			}
			if (r.veteran && group == 1 && !spare) {
				if (action == "spare") {
					spare = 1;
					v.message = "The spare stand picks up the drums. Three other loops never missed a beat.";
				}
			} else if (stations == 15 && action == (group == 2 ? "grille" : "mix")) {
				playing = 1;
				if (r.veteran) ring = r.now + 8000;
			}
		} else if (playing) {
			for (int i = 0; i < 4; ++i) {
				if (action != Pads[i].id) continue;
				if (i != Phrases[group][beat]) {
					beat = 0;
					misses = std::min(2, misses + 1);
					v.message = "A sour note! Start this line again.";
				} else if (++beat == 4) {
					playing = beat = misses = 0;
					ring = 0;
					++group;
					if (group == 3) {
						v.awards.push_back("NS01");
						if (r.veteran) v.awards.push_back("NS01-vet");
						v.message = "Five parts in harmony. A very small drummer takes a very long bow.";
					} else {
						v.message = group == 1 ? "The first loop locks in!" : "A fifth pulse echoes below you.";
					}
				} else {
					v.message = Pads[i].sound;
				}
				break;
			}
		}

		if (group == 3) {
			v.clue = "The grille swings open. Tiny skunk prints lead towards Pet Cove.";
		} else if (playing) {
			v.clue = group == 2 ? "Answer the loose tile" : "Play the mixer pattern";
			for (int i = 0; i < 4; ++i) {
				v.clue += i == 0 ? "   " : " / ";
				if (i < beat) v.clue += "+";
				v.clue += Pads[Phrases[group][i]].shape;
			}
			v.clue += ". Beat " + std::to_string(beat + 1) + " of 4.";
			if (misses >= 2) v.clue += std::string(" Step on ") + Pads[Phrases[group][beat]].shape + ".";
			for (const auto& pad : Pads) v.choices.push_back({pad.id, pad.shape});
			v.deadline = ring;
		} else if (stations != 15) {
			v.clue = "Four instruments. Five shadows. Restore the band in any order.";
			for (int i = 0; i < 4; ++i) {
				const auto& pad = Pads[i];
				v.choices.push_back({std::string("restore-") + pad.id,
					std::string(stations & (1 << i) ? "Tap " : "Restore ") + pad.instrument + " / " + pad.shape});
			}
			v.choices.push_back({"echo", "Check the echo"});
		} else if (r.veteran && group == 1 && !spare) {
			v.clue = "A skunk swiped the drums! Move the circle tile while the other three loop.";
			v.choices.push_back({"spare", "Use the spare stand"});
		} else {
			v.clue = group == 2 ? "Follow the fifth pulse to a loose tile under the stage." :
				(group == 1 ? "One phrase left on the mixer." : "The band is ready. Copy two lines of four shapes.");
			v.clue += r.veteran ? " Each line lasts 8 seconds." : " Take your time.";
			if (group == 2) v.choices.push_back({"grille", "Lift the grille"});
			else v.choices.push_back({"mix", "Start the mixer"});
		}

		xml.SetAttribute("stations", stations);
		xml.SetAttribute("group", group);
		xml.SetAttribute("beat", beat);
		xml.SetAttribute("playing", playing);
		xml.SetAttribute("misses", misses);
		xml.SetAttribute("spare", spare);
		xml.SetAttribute("ring", ring);
		return v;
	}

	namespace {
		enum Cart { Parked, Dragging, Saved, Lost };
		enum Aim { Idle, WestPost, EastPost, Dodge, HeadOn, Web, Bait };
		enum Build { None, Barricade, Bouncer };

		struct Yard {
			int posts = 3, misses = 0, pile = 0, energy = 4;
			int build = None, last = None, moved = 0, aim = Idle;
			int catches = 0, cart = Parked, done = 0;
			int64_t charge = 0, exposed = 0, web = 0;

			bool Load(const tinyxml2::XMLElement& xml) {
				if (!xml.FirstAttribute()) return true;
				if (!Read(xml, "posts", posts, 3) || !Read(xml, "misses", misses, 2) ||
					!Read(xml, "pile", pile, 1) || !Read(xml, "energy", energy, 4) ||
					!Read(xml, "build", build, Bouncer) || !Read(xml, "last", last, Bouncer) ||
					!Read(xml, "moved", moved, 1) || !Read(xml, "aim", aim, Bait) ||
					!Read(xml, "catches", catches, 3) || !Read(xml, "cart", cart, Lost) ||
					!Read(xml, "done", done, 1) || !Read(xml, "charge", charge, MaxTime) ||
					!Read(xml, "exposed", exposed, MaxTime) || !Read(xml, "web", web, MaxTime)) return false;
				if ((aim != Idle) != (charge != 0) || (cart == Dragging) != (web != 0) ||
					(cart == Parked) != (catches == 0) || (done && (catches != 3 || cart == Dragging))) return false;
				if (pile != (posts != 3 || misses == 2) || energy % 2) return false;
				if ((!pile && (build || last)) || (catches && !last)) return false;
				if (exposed && (charge || build || !last)) return false;
				if (catches == 3 && (charge || build || exposed)) return false;
				if ((aim >= HeadOn && !build) || (aim > Idle && aim < HeadOn && pile)) return false;
				return !moved || build;
			}

			void Save(tinyxml2::XMLElement& xml) const {
				xml.SetAttribute("posts", posts);
				xml.SetAttribute("misses", misses);
				xml.SetAttribute("pile", pile);
				xml.SetAttribute("energy", energy);
				xml.SetAttribute("build", build);
				xml.SetAttribute("last", last);
				xml.SetAttribute("moved", moved);
				xml.SetAttribute("aim", aim);
				xml.SetAttribute("catches", catches);
				xml.SetAttribute("cart", cart);
				xml.SetAttribute("done", done);
				xml.SetAttribute("charge", charge);
				xml.SetAttribute("exposed", exposed);
				xml.SetAttribute("web", web);
			}

			bool Counter(bool veteran) const { return veteran && build && build == last && !moved; }

			void Impact(bool veteran, View& v) {
				if (aim == Dodge) {
					if (++misses == 2) {
						pile = 1;
						v.message = "Two clean misses. The foreman tips his spare bricks over the wall.";
					} else v.message = "Both posts stand. Lure it into one, or sidestep again for spare bricks.";
				} else if (aim == WestPost || aim == EastPost) {
					posts &= ~aim;
					pile = 1;
					v.message = "The support comes apart in a shower of bricks!";
				} else if (aim == Bait) {
					posts &= posts - 1;
					moved = 1;
					v.message = "The claw hits a post instead. Your build now has a clear shot.";
				} else {
					if (aim == Web && charge < web) {
						cart = Saved;
						web = 0;
						v.message = "The charge cuts the web! ";
					}
					if (Counter(veteran)) {
						v.message += build == Barricade ? "It tunneled under the barricade. Move it first!" :
							"It webbed the landing. Try a barricade!";
					} else {
						exposed = charge + 6000;
						v.message += build == Barricade ? "It hit the barricade!" : "You bounce onto its shell!";
					}
					last = build;
					build = moved = 0;
				}
				aim = Idle;
				charge = 0;
			}
		};
	}

	View Wall(Room& r) {
		Yard y;
		View v;
		v.title = "The Wrong Side of the Wall";
		if (!y.Load(r.state) || r.now < 0 || r.now > MaxTime) {
			v.invalid = true;
			return v;
		}
		const auto action = r.action;
		// Use the actual impact time even when a browser tab sleeps through
		// several deadlines. Opening a catch always needs a new player action.
		if (y.charge && y.charge <= r.now) y.Impact(r.veteran, v);
		if (y.exposed && y.exposed <= r.now) {
			y.exposed = 0;
			v.message = "The shell snapped shut. Reuse the bricks for another pass.";
		}
		if (y.web && y.web <= r.now) {
			y.cart = Lost;
			y.web = 0;
			v.message += " The cart disappeared down the mine. The latch still counts.";
		}

		if (!y.done) {
			if (action == "resume" || (action == "smash" && y.pile && !y.charge && y.catches != 3)) {
				y.aim = Idle;
				y.charge = y.exposed = 0;
				y.build = y.moved = 0;
				y.energy = 4;
				if (action == "smash") v.message = "Back at the wall. Open catches stay open.";
			} else if (action == "cut" && y.cart == Dragging && !y.charge) {
				y.cart = Saved;
				y.web = 0;
				v.message = "You cut the web. The cart rolls back to safety.";
			} else if (y.catches == 3 && action == "latch") {
				y.done = 1;
				if (y.cart == Dragging) {
					y.cart = Lost;
					y.web = 0;
				}
				v.awards.push_back("AG03");
				if (y.cart == Saved) v.awards.push_back("AG03-cart");
				if (r.veteran) v.awards.push_back("AG03-vet");
				v.message = "The foreman crosses out 'spider-proof' and writes 'spider-resistant'.";
			} else if (y.exposed) {
				const int side = action == "left" ? 1 : action == "right" ? 2 : 0;
				if (side && !(side & y.catches)) {
					y.exposed = 0;
					y.catches |= side;
					if (y.cart == Parked) {
						y.cart = Dragging;
						y.web = r.now + 20000;
						v.message = "Spiderlings have the cart! Cut the web or send a charge through it within 20 seconds.";
					}
				}
			} else if (!y.charge && y.catches != 3) {
				if (!y.pile) {
					if (action == "lure-left") y.aim = WestPost;
					if (action == "lure-right") y.aim = EastPost;
					if (action == "sidestep") y.aim = Dodge;
				} else if (!y.build) {
					if (action == "pickup") y.energy = std::min(4, y.energy + 2);
					if (y.energy >= 2 && (action == "barricade" || action == "bouncer")) {
						y.build = action == "barricade" ? Barricade : Bouncer;
						y.energy -= 2;
					}
				} else if (action == "dismantle") {
					y.build = y.moved = 0;
				} else if (action == "charge") {
					y.aim = HeadOn;
				} else if (action == "through-web" && y.cart == Dragging) {
					if (r.now + 2500 < y.web) y.aim = Web;
					else v.message = "Too late for a charge! Cut the web now.";
				} else if (y.Counter(r.veteran)) {
					if (action == "move") y.moved = 1;
					if (action == "bait" && y.posts) y.aim = Bait;
				}
				if (y.aim) y.charge = r.now + 2500;
			}
		}

		if (y.done) v.clue = "The latch is free. The wall slides open.";
		else if (y.charge) {
			v.clue = y.aim == Web ? "Dust ripples straight toward the web!" :
				(y.aim == Dodge ? "Step aside! The ripple runs between the posts." : "Dust ripples along the lane. Incoming burrow!");
			v.deadline = y.charge;
		} else if (y.exposed) {
			v.clue = "Shell exposed for six seconds! Pry open one catch.";
			if (!(y.catches & 1)) v.choices.push_back({"left", "Left catch"});
			if (!(y.catches & 2)) v.choices.push_back({"right", "Right catch"});
			v.deadline = y.exposed;
		} else if (y.catches == 3) {
			v.clue = "Both catches open. Release the jammed wall latch.";
			v.choices.push_back({"latch", y.cart == Dragging ? "Finish without the cart" : "Release latch"});
		} else if (!y.pile) {
			v.clue = "The foreman swears this wall is spider-proof. Something is digging under it. Break a post for bricks.";
			v.choices = {{"lure-left", "Lure to left post"}, {"lure-right", "Lure to right post"}, {"sidestep", "Sidestep"}};
		} else if (!y.build) {
			v.clue = "One pile. Stop its charge or bounce onto its shell. Imagination " + std::to_string(y.energy) + "/4.";
			if (y.energy >= 2) v.choices = {{"barricade", "Barricade (-2)"}, {"bouncer", "Bouncer (-2)"}};
			if (y.energy < 4) v.choices.push_back({"pickup", "Collect Imagination (+2)"});
		} else {
			v.clue = y.build == Barricade ? "Barricade braced. Draw the spider into it." : "Bouncer set. Time to ride!";
			if (y.Counter(r.veteran)) {
				v.clue = "Raised claw! It remembers this build. Move it, bait the strike or change builds.";
				v.choices.push_back({"move", "Reposition pile"});
				if (y.posts) v.choices.push_back({"bait", "Bait claw into post"});
			}
			v.choices.push_back({"charge", "Draw charge"});
			if (y.cart == Dragging && r.now + 2500 < y.web) v.choices.push_back({"through-web", "Charge through web"});
			v.choices.push_back({"dismantle", "Dismantle"});
		}
		if (y.cart == Dragging) {
			v.clue += " Cart in danger!";
			if (!y.charge) v.choices.push_back({"cut", "Cut the web"});
			if (!v.deadline || y.web < v.deadline) v.deadline = y.web;
		} else if (y.cart == Saved) v.clue += " Cart safe.";
		else if (y.cart == Lost) v.clue += " Cart lost.";
		if (!y.done && y.pile && !y.charge && y.catches != 3) v.choices.push_back({"smash", "Respawn at wall"});
		y.Save(r.state);
		return v;
	}
}
