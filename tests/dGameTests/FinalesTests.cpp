#include "Pilot.h"

#include <algorithm>
#include <cstdlib>
#include <iostream>

namespace {
	using namespace Plus::Pilot;

	void Check(bool ok, int line) {
		if (!ok) {
			std::cerr << "Finale check failed at line " << line << '\n';
			std::exit(EXIT_FAILURE);
		}
	}
	#define CHECK(expr) Check((expr), __LINE__)

	struct Run {
		View (*play)(Room&);
		bool veteran = false, assist = false;
		tinyxml2::XMLDocument doc;

		explicit Run(View (*job)(Room&), bool vet = false, bool help = false)
			: play(job), veteran(vet), assist(help) { doc.InsertEndChild(doc.NewElement("state")); }

		View At(std::int64_t now, std::string_view action = "") {
			if (action == "resume") {
				tinyxml2::XMLPrinter printer(nullptr, true);
				doc.Print(&printer);
				CHECK(doc.Parse(printer.CStr()) == tinyxml2::XML_SUCCESS);
			}
			Room room{*doc.RootElement(), action, veteran, assist, now};
			auto result = play(room);
			CHECK(!result.invalid && (!result.deadline || result.deadline > now));
			if (action != "place" && action != "brick") CHECK(result.awards.empty());
			return result;
		}

		int Get(const char* key) const { return doc.RootElement()->IntAttribute(key, -99); }
	};

	bool Offers(const View& v, std::string_view id) {
		return std::any_of(v.choices.begin(), v.choices.end(), [id](const Choice& c) { return c.id == id; });
	}

	void Rig(Run& run, std::string_view method) {
		run.At(0, "bell");
		run.At(10, method);
		run.At(20, "build");
		run.At(30, "build");
		CHECK(run.Get("builds") == 1 && run.Get("energy") == 1);
		run.At(40, "pickup");
		run.At(50, "build");
		CHECK(run.Get("builds") == 2);
	}

	void Winch(bool assist) {
		Run run(Statue, false, assist);
		CHECK(run.At(0, "place").awards.empty());
		Rig(run, "winch");
		const auto ready = assist ? 3100 : 6100;
		CHECK(run.At(100, "crank").deadline == ready);
		CHECK(!Offers(run.At(ready - 1, "east"), "place"));
		CHECK(Offers(run.At(ready, "east"), "place"));
		CHECK(Offers(run.At(160000, "resume"), "place"));
		CHECK(run.At(160001, "place").awards == std::vector<std::string>{"PP-final"});
		CHECK(run.At(160002, "place").awards.empty());
	}

	void Tides() {
		Run run(Statue);
		Rig(run, "winch");
		CHECK(run.At(19999).deadline == 20000);
		CHECK(run.At(20000, "crank").deadline == 25000);
		CHECK(!Offers(run.At(26000), "east"));
		CHECK(run.Get("builds") == 2);
		run.At(30000, "dismantle");
		run.At(30001, "float");
		run.At(30002, "build");
		run.At(30003, "build");
		CHECK(Offers(run.At(30004, "launch"), "east"));
		CHECK(Offers(run.At(150000, "east"), "bell"));
		CHECK(run.Get("builds") == 1 && run.Get("route") == 2);
		run.At(150001, "bell");
		run.At(150002, "build");
		CHECK(!Offers(run.At(175000, "launch"), "east"));
		CHECK(Offers(run.At(175001, "launch"), "west"));
		run.At(175002, "west");
		CHECK(run.At(175003, "place").awards.size() == 1);
	}

	void Customs() {
		Run run(Statue, true);
		Rig(run, "copy");
		CHECK(Offers(run.At(60, "distract"), "decoy"));
		CHECK(!Offers(run.At(70, "west"), "place"));
		run.At(80, "distract");
		CHECK(!Offers(run.At(90, "decoy"), "decoy"));
		CHECK(!Offers(run.At(25000, "east"), "place")); // the previous tide's decoy has expired
		CHECK(Offers(run.At(25001, "distract"), "decoy"));
		run.At(25002, "decoy");
		CHECK(Offers(run.At(25003, "east"), "place"));
		const std::vector<std::string> keys{"PP-final", "PP-final-vet"};
		CHECK(run.At(25003, "place").awards == keys);
		CHECK(run.At(25004, "place").awards.empty());

		Run recalled(Statue, true);
		Rig(recalled, "copy");
		CHECK(Offers(recalled.At(60, "resume"), "bell"));
		CHECK(recalled.Get("builds") == 1);
		recalled.At(70, "bell");
		recalled.At(80, "build");
		recalled.At(90, "distract");
		CHECK(Offers(recalled.At(100, "east"), "place"));
	}

	void Rails() {
		Run run(Drill);
		CHECK(run.At(0, "brick").awards.empty());
		CHECK(run.At(0, "bait-left").deadline == 2000);
		CHECK(run.At(2000, "junction").deadline == 5000);
		CHECK(run.Get("energy") == 2 && run.Get("seams") == 0);
		CHECK(run.At(5000, "bait-left").deadline == 12000);
		CHECK(run.At(17000, "bait-right").deadline == 24000);
		CHECK(run.Get("seams") == 1);
		CHECK(Offers(run.At(29000), "step"));
		CHECK(run.At(29001, "brick").awards.empty());
		run.At(29002, "step");
		CHECK(Offers(run.At(29003, "resume"), "latch"));
		run.At(29004, "latch");
		CHECK(run.At(29005, "brick").awards == std::vector<std::string>{"S6-final"});
		CHECK(run.At(29006, "brick").awards.empty());
	}

	void VeteranRails(bool assist) {
		Run run(Drill, true, assist);
		CHECK(Offers(run.At(0, "bait-left"), "cart") == assist);
		run.At(1999, "cart");
		if (!assist) run.At(1999, "junction");
		CHECK(run.Get("rail") == 2 && run.Get("energy") == (assist ? 2 : 0));
		run.At(5000, "pickup");
		CHECK(run.Get("seams") == 2 && run.Get("energy") == 2);
		run.At(6000, "bait-left");
		run.At(12000);
		CHECK(run.Get("rail") == 3);
		run.At(15000, "resume");
		CHECK(run.Get("seams") == 2 && run.Get("pass") == -1);
		run.At(15001, "bait-wall");
		CHECK(run.Get("rail") == 1);
		run.At(20001, "step");
		run.At(20002, "latch");
		const std::vector<std::string> keys{"S6-final", "S6-final-vet"};
		CHECK(run.At(20003, "brick").awards == keys);
		CHECK(run.At(20004, "brick").awards.empty());
	}

	void DamagedSaves() {
		for (auto play : {Statue, Drill}) {
			Run run(play);
			run.At(0, play == Statue ? "bell" : "bait-right");
			auto& state = *run.doc.RootElement();
			state.SetAttribute("energy", "2bad");
			Room room{state, "resume", false, false, 1};
			CHECK(play(room).invalid && state.Attribute("energy", "2bad"));
			state.SetAttribute("energy", 2);
			state.SetAttribute(play == Statue ? "cargo" : "cabin", 2);
			CHECK(play(room).invalid);
		}
	}
}

int main() {
	Winch(false);
	Winch(true);
	Tides();
	Customs();
	Rails();
	VeteranRails(false);
	VeteranRails(true);
	DamagedSaves();
}
