#include "Pilot.h"

#include <cstdlib>
#include <iostream>
#include <string_view>

namespace {
	using namespace Plus::Pilot;

	void Check(bool success, std::string_view reason) {
		if (!success) {
			std::cerr << "GardensTests failed: " << reason << '\n';
			std::exit(EXIT_FAILURE);
		}
	}

	struct Run {
		tinyxml2::XMLDocument doc;
		View (*play)(Room&);
		bool veteran;
		int64_t now = 1000000;
		View v;

		Run(View (*game)(Room&), bool mode = false) : play(game), veteran(mode) {
			doc.InsertEndChild(doc.NewElement("state"));
			Step("resume");
		}

		int Get(const char* key) const { return doc.RootElement()->IntAttribute(key, -1); }

		bool Offers(std::string_view id) const {
			for (const auto& choice : v.choices) if (choice.id == id) return true;
			return false;
		}

		void Step(std::string_view action, int delay = 0, bool stale = false) {
			if (!stale && !action.empty() && action != "resume") Check(Offers(action), action);
			now += delay;
			Room room{*doc.RootElement(), action, veteran, false, now};
			v = play(room);
			Check(!v.invalid, "valid action damaged a checkpoint");
			if (action != "latch" && action != "square") Check(v.awards.empty(), "unexpected payout");
		}

		void Resume() {
			tinyxml2::XMLPrinter printer;
			doc.Print(&printer);
			Check(doc.Parse(printer.CStr()) == tinyxml2::XML_SUCCESS, "XML reload");
			Step("resume");
		}

		void Corrupt(const char* key, const char* value) {
			doc.RootElement()->SetAttribute(key, value);
			Room room{*doc.RootElement(), "resume", veteran, false, now};
			Check(play(room).invalid && doc.RootElement()->Attribute(key, value), "accepted or changed invalid save");
		}
	};

	void Band(bool veteran) {
		Run game(Concert, veteran);
		game.Step("echo");
		game.Step("restore-star");
		game.Step("restore-star");
		game.Step("restore-square");
		game.Resume();
		Check(game.Get("stations") == 12 && !game.Offers("mix"), "station mask");
		game.Step("restore-circle");
		game.Step("restore-triangle");
		game.Step("mix");
		Check(game.v.deadline == (veteran ? game.now + 8000 : 0), "phrase deadline");
		game.Step("triangle");
		game.Step("triangle");
		Check(game.v.clue.find("Step on Circle") != std::string::npos, "two misses should offer a hint");
		game.Step("circle", veteran ? 0 : 60000);
		game.Step("triangle");
		game.Step("square");
		Check(game.v.awards.empty(), "third beat paid");
		game.Step("star");
		game.Resume();
		if (veteran) {
			Check(!game.Offers("mix"), "stolen tile ignored");
			game.Step("spare");
			game.Step("mix");
			game.Step("star");
			game.Step("square", 8000);
			Check(game.Get("beat") == 0 && game.Get("group") == 1 && game.v.awards.empty(), "late pad");
		}
		for (auto step : {"mix", "star", "square", "circle", "triangle"}) game.Step(step);
		Check(game.v.awards.empty() && game.Offers("grille"), "missing answering phrase");
		for (auto step : {"grille", "triangle", "circle", "star", "square"}) game.Step(step);
		Check(game.v.awards.size() == (veteran ? 2u : 1u) && game.v.awards.front() == "NS01" &&
			(!veteran || game.v.awards.back() == "NS01-vet"), "concert completion");
		game.Resume();
		game.Step("square", 0, true);
		Check(game.v.awards.empty() && game.v.choices.empty(), "duplicate concert");
		game.Corrupt("beat", "2x");
	}

	void WallRescue() {
		Run game(Wall);
		game.Step("lure-left");
		Check(game.v.deadline == game.now + 2500, "charge warning");
		game.Step("", 2499);
		Check(!game.Offers("bouncer"), "early pile");
		game.Step("", 1);
		game.Step("barricade");
		game.Step("charge");
		game.Step("", 2500);
		Check(game.v.deadline == game.now + 6000, "catch window");
		game.Step("left", 5999);
		const auto web = game.now + 20000;
		Check(game.v.deadline == web, "cart window");
		game.Resume();
		Check(game.v.deadline == web && game.Get("catches") == 1, "resume first catch");
		game.Step("bouncer");
		game.Step("through-web");
		game.Step("", 2500);
		game.Step("left", 0, true);
		Check(game.Get("cart") == 2 && game.Get("catches") == 1, "same catch counted twice");
		game.Step("right");
		game.Step("latch");
		Check(game.v.awards == std::vector<std::string>{"AG03", "AG03-cart"}, "model pack");
		game.Resume();
		game.Step("latch", 0, true);
		Check(game.v.awards.empty(), "duplicate wall win");
		game.Corrupt("catches", "0");
	}

	void WallVeteran() {
		Run game(Wall, true);
		for (int i = 0; i < 2; ++i) {
			game.Step("sidestep");
			game.Step("", 2500);
		}
		Check(game.Get("posts") == 3 && game.Get("pile") == 1, "foreman did not drop spare bricks");
		game.Step("bouncer");
		game.Step("dismantle");
		game.Step("barricade");
		game.Step("charge");
		game.Step("", 8500);
		Check(!game.Offers("left") && game.Get("energy") == 0, "missed window");
		game.Step("pickup");
		game.Step("barricade");
		Check(game.Offers("move"), "missing counter warning");
		game.Step("charge");
		game.Step("", 2500);
		Check(!game.Offers("left"), "counter failed");
		game.Step("pickup");
		game.Step("barricade");
		game.Step("bait");
		game.Step("", 2500);
		game.Step("charge");
		game.Step("", 2500);
		game.Step("right");
		game.Step("", 20000);
		game.Step("smash");
		Check(game.Get("cart") == 3 && game.Get("catches") == 2, "smash undid cart loss or catch");
		game.Step("barricade");
		game.Step("move");
		game.Step("charge");
		game.Step("", 2500);
		game.Step("left");
		game.Step("latch");
		Check(game.v.awards == std::vector<std::string>{"AG03", "AG03-vet"}, "lost cart blocked clear");
	}

	void WallLateRescue() {
		Run game(Wall, true);
		game.Step("lure-right");
		game.Step("", 2500);
		game.Step("barricade");
		game.Step("charge");
		game.Step("", 2500);
		game.Step("left");
		game.Step("bouncer", 17500);
		Check(!game.Offers("through-web") && game.Offers("cut"), "lure too late");
		game.Step("cut", 2499);
		game.Step("charge");
		game.Step("", 2500);
		game.Step("right");
		game.Step("latch");
		Check(game.v.awards == std::vector<std::string>{"AG03", "AG03-cart", "AG03-vet"}, "late cut and Veteran win");
	}
}

int main() {
	Band(false);
	Band(true);
	WallRescue();
	WallVeteran();
	WallLateRescue();
}
