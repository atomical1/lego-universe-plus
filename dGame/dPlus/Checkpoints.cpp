#include "Checkpoints.h"
#include "SaveSection.h"

namespace Plus {
	namespace {
		constexpr const char* Key = "S602";
	}

	Freight ReadFreight(const tinyxml2::XMLDocument& doc) {
		if (!Save::Compatible(doc)) return Freight::Invalid;
		const auto* plus = doc.RootElement()->FirstChildElement("plus");
		if (!plus) return Freight::None;

		const auto* job = plus->FirstChildElement(Key);
		if (!job) return Freight::None;
		if (job->NextSiblingElement(Key)) return Freight::Invalid;
		if (job->Attribute("stage", "braced")) return Freight::Braced;
		if (job->Attribute("stage", "S602-open")) return Freight::Open;
		if (job->Attribute("stage", "load-a")) return Freight::LoadA;
		if (job->Attribute("stage", "load-b")) return Freight::LoadB;
		if (job->Attribute("stage", "S602-clear")) return Freight::Clear;
		return Freight::Invalid;
	}

	Result Apply(tinyxml2::XMLDocument& doc, const Event event, const bool enabled) {
		if (!enabled) return Result::Disabled;
		const auto state = ReadFreight(doc);
		if (state == Freight::Invalid) return Result::Invalid;

		const char* next = nullptr;
		auto result = Result::Saved;
		if (state == Freight::None && event == Event::BraceTurnout) {
			next = "braced";
		} else if (state == Freight::Braced && event == Event::FarSensor) {
			next = "S602-open";
			result = Result::Opening;
		} else if (state == Freight::Open && event == Event::DeliverA) {
			next = "load-a";
		} else if (state == Freight::Open && event == Event::DeliverB) {
			next = "load-b";
		} else if ((state == Freight::LoadA && event == Event::DeliverB) ||
			(state == Freight::LoadB && event == Event::DeliverA)) {
			next = "S602-clear";
			result = Result::Chapter;
		} else {
			return Result::Ignored;
		}

		auto* plus = Save::Section(doc);
		auto* job = plus->FirstChildElement(Key);
		if (!job) job = plus->InsertNewChildElement(Key);
		job->SetAttribute("stage", next);
		return result;
	}
}
