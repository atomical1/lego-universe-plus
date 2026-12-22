#include "Pilot.h"

#include <cstdlib>
#include <iostream>

namespace {
	using namespace Plus;
	using namespace Plus::Pilot;

	void Check(bool ok, int line) {
		if (!ok) {
			std::cerr << "Cargo check failed at line " << line << '\n';
			std::exit(EXIT_FAILURE);
		}
	}
	#define CHECK(expr) Check((expr), __LINE__)

	struct Run {
		View (*play)(Room&);
		tinyxml2::XMLDocument doc;
		std::int64_t now = 10000;

		explicit Run(View (*job)(Room&)) : play(job) {
			CHECK(doc.Parse("<state/>") == tinyxml2::XML_SUCCESS);
		}

		View Step(std::string_view action) {
			Room room{*doc.RootElement(), action, false, false, now};
			return play(room);
		}

		View Resume() {
			tinyxml2::XMLPrinter xml(nullptr, true);
			doc.Print(&xml);
			CHECK(doc.Parse(xml.CStr()) == tinyxml2::XML_SUCCESS);
			return Step("resume");
		}
	};

	void Dock(bool split) {
		Run run(Crane);
		CHECK(run.Step("lower").awards.empty());
		run.Step("untangle");
		if (split) {
			run.Step("block");
			run.Resume();
			run.Step("block");
		} else {
			run.Step("flood");
		}
		run.Step("practice");
		run.Step("east");
		run.Step("release");
		CHECK(run.Step("lower").awards.empty()); // Brake held the boom over the warehouse.
		CHECK(run.Step("all").awards.empty());
		run.Step("east");
		CHECK(run.Step("lower").awards == std::vector<std::string>{"PP02-open"});
		CHECK(run.Step("lower").awards.empty());
		CHECK(run.Step("all").awards.empty()); // Four on an unsupported barge capsizes.
		CHECK(run.doc.RootElement()->IntAttribute("delivered") == 0);
		run.Resume();
		if (split) {
			CHECK(run.Step("half").awards.empty());
			run.Resume();
			CHECK(run.Step("all").awards.empty());
			CHECK(run.doc.RootElement()->IntAttribute("delivered") == 2);
			CHECK(run.Step("half").awards == std::vector<std::string>{"PP02-clear"});
		} else {
			run.Step("pontoon");
			CHECK(run.Step("all").awards == std::vector<std::string>{"PP02-clear"});
		}
		CHECK(run.Resume().choices.empty());
		CHECK(run.Step("half").awards.empty());
		CHECK(run.Step("all").awards.empty());
	}

	void Yard(bool split) {
		Run run(FreightYard);
		CHECK(run.Step("brace").freight.empty());
		run.Step(split ? "ride" : "roof");
		CHECK(run.Step("test").deadline == 0);
		CHECK(run.Step("brace").freight == std::vector<Event>{Event::BraceTurnout});
		CHECK(run.Step("brace").freight.empty());
		CHECK(run.Step("both").freight.empty());
		CHECK(run.Step("test").deadline == 12000);
		run.now = 13000;
		CHECK(run.Resume().awards.empty()); // Detached cart cannot reach the sensor.
		CHECK(run.Step("").freight.empty());
		CHECK(run.Step("test").deadline == 15000);
		run.now = 14999;
		CHECK(run.Step("").awards.empty());
		run.now = 15000;
		const auto open = run.Step("");
		CHECK(open.freight == std::vector<Event>{Event::FarSensor});
		CHECK(open.awards == std::vector<std::string>{"S602-open"});
		CHECK(run.Step("").awards.empty());
		run.Step("reinforce"); // Two remaining Imagination cannot buy the upgrade.
		CHECK(run.Step("both").freight == std::vector<Event>{Event::Derail});
		if (split) {
			CHECK(run.Step("b").freight == std::vector<Event>{Event::DeliverB});
			run.Resume();
			CHECK(run.Step("b").freight.empty());
			CHECK(run.Step("both").freight.empty());
			const auto clear = run.Step("a");
			CHECK(clear.freight == std::vector<Event>{Event::DeliverA});
			CHECK(clear.awards == std::vector<std::string>{"S602-clear"});
		} else {
			run.Step("pickup");
			run.Step("reinforce");
			CHECK(run.doc.RootElement()->IntAttribute("imagination") == 0);
			run.Resume();
			const auto clear = run.Step("both");
			CHECK((clear.freight == std::vector<Event>{Event::DeliverA, Event::DeliverB}));
			CHECK(clear.awards == std::vector<std::string>{"S602-clear"});
		}
		CHECK(run.Resume().choices.empty());
		CHECK(run.Step("a").freight.empty());
		CHECK(run.Step("both").awards.empty());
	}
}

int main() {
	for (bool split : {true, false}) {
		Dock(split);
		Yard(split);
	}
	Run dock(Crane);
	dock.doc.RootElement()->SetAttribute("delivered", 2);
	CHECK(dock.Step("half").invalid);
	Run yard(FreightYard);
	yard.doc.RootElement()->SetAttribute("survey", "1x");
	CHECK(yard.Step("brace").invalid);
	yard.doc.RootElement()->SetAttribute("survey", 1);
	yard.doc.RootElement()->SetAttribute("loads", 2);
	CHECK(yard.Step("a").invalid);
}
