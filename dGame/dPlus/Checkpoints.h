#pragma once

namespace tinyxml2 { class XMLDocument; }

namespace Plus {
	// Internal observations only. The encounter must authenticate the builder,
	// repaired test cart and two unique load identities before emitting events.
	enum class Event { StandAtSwitch, BraceTurnout, FarSensor, DeliverA, DeliverB, Derail };
	enum class Result { Ignored, Saved, Opening, Chapter, Invalid, Disabled };
	enum class Freight { None, Braced, Open, LoadA, LoadB, Clear, Invalid };

	Freight ReadFreight(const tinyxml2::XMLDocument& doc);

	// Stages checkpoint evidence in the character snapshot. A result is neither
	// a database acknowledgment nor authorization to credit currency.
	Result Apply(tinyxml2::XMLDocument& doc, Event event, bool enabled);
}
