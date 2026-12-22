#include "Rewards.h"
#include "Vouchers.h"
#include "Checkpoints.h"
#include "tinyxml2.h"
#include <cstdlib>
#include <iostream>
using namespace Plus;
using namespace tinyxml2;
namespace {
	void Check(bool ok, int line) {
		if (!ok) { std::cerr << "Reward check failed at " << line << '\n'; std::exit(1); }
	}
	#define CHECK(x) Check((x), __LINE__)
	void Init(XMLDocument& d, int score) {
		CHECK(d.Parse("<obj><char cc='10'/></obj>") == XML_SUCCESS);
		d.RootElement()->FirstChildElement("char")->SetAttribute("ls", score);
		CHECK(StageReward(d, Award::Enroll) == Settlement::Staged);
		CHECK(StageReward(d, Award::Enroll) == Settlement::Duplicate);
	}
	auto* Ledger(XMLDocument& d) { return d.RootElement()->FirstChildElement("plus")->FirstChildElement("rewards"); }
	int Score(XMLDocument& d) { return d.RootElement()->FirstChildElement("char")->IntAttribute("ls"); }
	void Pay(XMLDocument& d, Award a, int native = 0) {
		CHECK(StageReward(d, a, native) == Settlement::Staged);
		CHECK(StageReward(d, a, native) == Settlement::Duplicate);
	}
}
void VoucherChecks() {
	XMLDocument d;
	Init(d, 40870);
	Pay(d, Award::NS01);
	Pay(d, Award::AG03);

	Fitting fit2{2, 2002, 7002, 10, 10, true, true, false, false, true, false};
	Fitting invalid = fit2;
	invalid.rank = 1;
	CHECK(ReserveFitting(d, invalid) == Settlement::Invalid);
	invalid = fit2;
	invalid.requiredLevel = 11;
	CHECK(ReserveFitting(d, invalid) == Settlement::Invalid);
	invalid = fit2;
	invalid.playerLevel = 9;
	CHECK(ReserveFitting(d, invalid) == Settlement::Invalid);
	invalid = fit2;
	invalid.ownedKit = false;
	CHECK(ReserveFitting(d, invalid) == Settlement::Invalid);
	invalid = fit2;
	invalid.sameFaction = false;
	CHECK(ReserveFitting(d, invalid) == Settlement::Invalid);
	invalid = fit2;
	invalid.alreadyOwned = true;
	CHECK(ReserveFitting(d, invalid) == Settlement::Invalid);
	invalid = fit2;
	invalid.valiant = true;
	CHECK(ReserveFitting(d, invalid) == Settlement::Invalid);
	fit2.space = false;
	CHECK(ReserveFitting(d, fit2) == Settlement::Invalid); // bag is full

	fit2.space = true;
	CHECK(ReserveFitting(d, fit2) == Settlement::Staged);
	auto* ledger = Ledger(d);
	CHECK(ledger->Attribute("voucher2", "reserved"));
	auto* fitting2 = ledger->FirstChildElement("fitting2");
	CHECK(fitting2 != nullptr);
	CHECK(fitting2->UnsignedAttribute("item") == 2002);
	CHECK(fitting2->UnsignedAttribute("book") == 7002);

	XMLPrinter printer(nullptr, true);
	d.Print(&printer);
	XMLDocument reloaded;
	CHECK(reloaded.Parse(printer.CStr()) == XML_SUCCESS);
	CHECK(ReserveFitting(reloaded, fit2) == Settlement::Duplicate);

	CHECK(ConfirmFitting(reloaded, {2, 2002, 7002, 0, 0}) == Settlement::Invalid);
	CHECK(ConfirmFitting(reloaded, {2, 2002, 7002, 1, 1}) == Settlement::Invalid);
	CHECK(ConfirmFitting(reloaded, {2, 2002, 0, 1, 0}) == Settlement::Invalid);
	CHECK(ConfirmFitting(reloaded, {2, 2002, 7002, 0, 1}) == Settlement::Staged);
	CHECK(ConfirmFitting(reloaded, {2, 2002, 7002, 1, 0}) == Settlement::Duplicate);
	CHECK(ReserveFitting(reloaded, fit2) == Settlement::Duplicate);
	Pay(reloaded, Award::RC01);
	CHECK(Ledger(reloaded)->IntAttribute("tokens") == 5);
	CHECK(reloaded.RootElement()->FirstChildElement("char")->IntAttribute("cc") == 10);

	XMLDocument rank3;
	Init(rank3, 40870);
	Pay(rank3, Award::NS01);
	Pay(rank3, Award::AG03);
	Fitting fit3{3, 3003, 7333, 20, 20, true, true, false, false, true, true};
	CHECK(ReserveFitting(rank3, fit3) == Settlement::Staged);
	auto* ledger3 = Ledger(rank3);
	CHECK(ledger3->Attribute("voucher3", "reserved"));
	auto* fitting3 = ledger3->FirstChildElement("fitting3");
	CHECK(fitting3 != nullptr);
	CHECK(fitting3->UnsignedAttribute("item") == 3003);
	CHECK(fitting3->UnsignedAttribute("book") == 0);
	XMLPrinter printer3(nullptr, true);
	rank3.Print(&printer3);
	XMLDocument reloaded3;
	CHECK(reloaded3.Parse(printer3.CStr()) == XML_SUCCESS);
	CHECK(ReserveFitting(reloaded3, fit3) == Settlement::Duplicate);
}
int main() {
	VoucherChecks();
	XMLDocument d;
	Init(d, 2170);
	CHECK(StageReward(d, "PP-final-vet") == Settlement::Invalid);
	CHECK(StageReward(d, "AG03-cart") == Settlement::Invalid);
	Pay(d, Award::PPFinal);
	Pay(d, Award::PPVeteran);
	Pay(d, Award::S6Final);
	CHECK(Score(d) == 2170 && Ledger(d)->IntAttribute("tokens") == 10);
	CHECK(Ledger(d)->FirstChildElement("PP-final")->Attribute("pending", "cargo-crane"));
	Pay(d, Award::PP02Open);
	Pay(d, Award::PP02Clear);
	CHECK(!Ledger(d)->Attribute("slot5"));
	Pay(d, Award::RC01);
	CHECK(Score(d) == 13310 && Ledger(d)->IntAttribute("tokens") == 70);
	Pay(d, Award::AG03);
	Pay(d, Award::Cart);
	Pay(d, Award::AGVeteran);
	CHECK(Score(d) == 13310 && Ledger(d)->IntAttribute("tokens") == 85);
	CHECK(Ledger(d)->FirstChildElement("AG03-cart")->Attribute("pending", "model-pack"));
	Ledger(d)->FirstChildElement("RC01")->SetAttribute("order", 1);
	CHECK(StageReward(d, Award::NS01) == Settlement::Invalid);
	Init(d, 2170);
	CHECK(StageReward(d, Award::S602Open) == Settlement::Invalid);
	CHECK(StageReward(d, Award::S602Clear) == Settlement::Invalid);
	Pay(d, Award::NS01);
	CHECK(Score(d) == 4295);
	CHECK(Apply(d, Event::BraceTurnout, true) == Result::Saved);
	CHECK(Apply(d, Event::FarSensor, true) == Result::Opening);
	Pay(d, Award::S602Open);
	CHECK(Score(d) == 6420 && Ledger(d)->BoolAttribute("slot5"));
	CHECK(Ledger(d)->Attribute("voucher2", "pending"));
	CHECK(StageReward(d, Award::S602Clear) == Settlement::Invalid);
	for (bool reverse : {false, true}) {
		Init(d, 1000);
		Pay(d, reverse ? Award::AG03 : Award::PP02Open);
		Pay(d, reverse ? Award::PP02Open : Award::AG03);
		CHECK(Score(d) == 6420 && Ledger(d)->LastChildElement()->IntAttribute("catchUp") == 1170);
	}
	Init(d, 2170);
	CHECK(StageReward(d, Award::PP02Clear) == Settlement::Invalid);
	Pay(d, Award::PP02Open);
	Pay(d, Award::PP02Clear);
	Pay(d, Award::RC01);
	CHECK(Score(d) == 13310 && Ledger(d)->IntAttribute("tokens") == 60);
	Pay(d, Award::AG03);
	CHECK(Ledger(d)->IntAttribute("tokens") == 65 && Score(d) == 13310);
	Init(d, 2295);
	Pay(d, Award::NS01, 125);
	CHECK(Score(d) == 4295 && Ledger(d)->FirstChildElement()->IntAttribute("topUp") == 2000);
	Init(d, 124369);
	CHECK(Ledger(d)->Attribute("voucher3", "pending"));
	Pay(d, Award::NS01);
	Pay(d, Award::PP02Open);
	Pay(d, Award::PP02Clear);
	CHECK(Score(d) == 124370 && d.RootElement()->FirstChildElement("char")->IntAttribute("cc") == 3010);
	CHECK(StageReward(d, Award::AG03, -1) == Settlement::Invalid);
}
