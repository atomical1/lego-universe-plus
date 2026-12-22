#include "Checkpoints.h"
#include "tinyxml2.h"

#include <cstdlib>
#include <iostream>
#include <memory>
#include <string>
#include <string_view>

namespace {

using Plus::Event;
using Plus::Result;

[[noreturn]] void Fail(std::string_view message) {
    std::cerr << "CheckpointTests: " << message << '\n';
    std::exit(EXIT_FAILURE);
}

void Require(bool condition, std::string_view message) {
    if (!condition) {
        Fail(message);
    }
}

std::unique_ptr<tinyxml2::XMLDocument> Load(const char* path) {
    auto document = std::make_unique<tinyxml2::XMLDocument>();
    const auto status = document->LoadFile(path);
    if (status != tinyxml2::XML_SUCCESS) {
        Fail(std::string("could not load fixture: ") + document->ErrorStr());
    }
    return document;
}

std::string Compact(const tinyxml2::XMLDocument& document) {
    tinyxml2::XMLPrinter printer(nullptr, true);
    document.Print(&printer);
    return printer.CStr();
}

void Expect(Plus::Event event, Result expected, tinyxml2::XMLDocument& document,
            bool enabled, std::string_view message) {
    Require(Plus::Apply(document, event, enabled) == expected, message);
}

void CheckOppositeOrder(const char* path) {
    auto document = Load(path);
    Expect(Event::BraceTurnout, Result::Saved, *document, true,
           "brace turnout should save in the alternate order");
    auto serialized = Compact(*document);
    auto reloaded = Load(path);
    Require(reloaded->Parse(serialized.c_str()) == tinyxml2::XML_SUCCESS,
            "could not reload alternate-order checkpoint");
    Expect(Event::FarSensor, Result::Opening, *reloaded, true,
           "far sensor should open after brace in alternate order");
    Expect(Event::DeliverB, Result::Saved, *reloaded, true,
           "first distinct delivery should save in alternate order");
    serialized = Compact(*reloaded);
    auto afterFirstDelivery = Load(path);
    Require(afterFirstDelivery->Parse(serialized.c_str()) == tinyxml2::XML_SUCCESS,
            "could not reload alternate-order delivery checkpoint");
    Expect(Event::DeliverB, Result::Ignored, *afterFirstDelivery, true,
           "repeated delivery should be ignored in alternate order");
    Expect(Event::DeliverA, Result::Chapter, *afterFirstDelivery, true,
           "other distinct delivery should advance chapter in alternate order");
    Expect(Event::DeliverA, Result::Ignored, *afterFirstDelivery, true,
           "duplicate delivery should be ignored in alternate order");
}

} // namespace

int main(int argc, char** argv) {
    if (argc != 2) {
        Fail("usage: CheckpointTests <test_xml_data.xml>");
    }

    auto document = Load(argv[1]);
    const std::string initialXml = Compact(*document);

    constexpr Event allEvents[] = {Event::StandAtSwitch, Event::BraceTurnout,
                                   Event::FarSensor, Event::DeliverA,
                                   Event::DeliverB, Event::Derail};
    for (const Event event : allEvents) {
        Expect(event, Result::Disabled, *document, false,
               "disabled event should return Disabled");
        Require(Compact(*document) == initialXml,
                "disabled event mutated the XML document");
    }

    Expect(Event::StandAtSwitch, Result::Ignored, *document, true,
           "switch event before brace should be ignored");
    Expect(Event::FarSensor, Result::Ignored, *document, true,
           "far sensor before brace should be ignored");
    Expect(Event::DeliverA, Result::Ignored, *document, true,
           "delivery before brace should be ignored");
    Expect(Event::BraceTurnout, Result::Saved, *document, true,
           "first brace turnout should save");
    Expect(Event::BraceTurnout, Result::Ignored, *document, true,
           "repeated brace turnout should be ignored");

    std::string serialized = Compact(*document);
    auto afterBrace = Load(argv[1]);
    Require(afterBrace->Parse(serialized.c_str()) == tinyxml2::XML_SUCCESS,
            "could not reload brace checkpoint");
    Expect(Event::FarSensor, Result::Opening, *afterBrace, true,
           "far sensor should open after brace");
    Expect(Event::FarSensor, Result::Ignored, *afterBrace, true,
           "repeated far sensor should be ignored");
    Expect(Event::StandAtSwitch, Result::Ignored, *afterBrace, true, "switch after opening");
    Expect(Event::DeliverA, Result::Saved, *afterBrace, true,
           "first distinct delivery should save");
    Expect(Event::Derail, Result::Ignored, *afterBrace, true, "derailment lost cargo");

    serialized = Compact(*afterBrace);
    auto afterFirstDelivery = Load(argv[1]);
    Require(afterFirstDelivery->Parse(serialized.c_str()) == tinyxml2::XML_SUCCESS,
            "could not reload first-delivery checkpoint");
    Expect(Event::DeliverA, Result::Ignored, *afterFirstDelivery, true,
           "repeated same delivery after reload should be ignored");
    Expect(Event::DeliverB, Result::Chapter, *afterFirstDelivery, true,
           "other distinct delivery should advance chapter");
    Expect(Event::DeliverB, Result::Ignored, *afterFirstDelivery, true,
           "duplicate second delivery should be ignored");

    CheckOppositeOrder(argv[1]);

    auto* obj = afterFirstDelivery->FirstChildElement("obj");
    Require(obj != nullptr, "fixture is missing its obj element");
    auto* plus = obj->FirstChildElement("plus");
    Require(plus != nullptr, "no persistent checkpoint");
    Require(Plus::ReadFreight(*afterFirstDelivery) == Plus::Freight::Clear, "expected clear");
    const auto finished = Compact(*afterFirstDelivery);
    for (auto event : allEvents) {
        Expect(event, Result::Ignored, *afterFirstDelivery, true, "replay advanced");
        Expect(event, Result::Disabled, *afterFirstDelivery, false, "disabled after save");
    }
    Require(Compact(*afterFirstDelivery) == finished, "replay changed XML");
    plus->SetAttribute("schema", "2");
    const auto future = Compact(*afterFirstDelivery);
    Expect(Event::BraceTurnout, Result::Invalid, *afterFirstDelivery, true, "unknown schema");
    Require(future == Compact(*afterFirstDelivery), "overwrote a newer save");
    obj->DeleteChild(plus);
    Require(Compact(*afterFirstDelivery) == initialXml,
            "removing a direct obj/plus child changed compact native XML");

    for (const char* bad : {"<obj/>", "<obj><char/><plus/><plus/></obj>",
             "<obj><char/><plus schema='1' rules='1.0'><S602 stage='lost'/></plus></obj>",
             "<obj><char/><plus schema='1' rules='1.0'><S602/><S602/></plus></obj>"}) {
        tinyxml2::XMLDocument doc;
        Require(doc.Parse(bad) == tinyxml2::XML_SUCCESS, "bad test input");
        const auto before = Compact(doc);
        Expect(Event::BraceTurnout, Result::Invalid, doc, true, "damaged save");
        Require(before == Compact(doc), "modified invalid checkpoint");
    }

    return EXIT_SUCCESS;
}
