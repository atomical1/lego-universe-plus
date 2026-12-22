#pragma once
#include <string_view>

namespace tinyxml2 { class XMLDocument; }

namespace Plus {
	// Trusted server observations, never packet values. Enroll only after faction choice.
	enum class Award {
		Enroll, NS01, AG03, PP02Open, PP02Clear, S602Open, S602Clear, RC01,
		PPFinal, S6Final, Cart, NSVeteran, AGVeteran, PPVeteran, S6Veteran
	};
	enum class Settlement { Disabled, Invalid, Duplicate, Conflict, Staged, Committed };

	// Input snapshot already includes the same-objective native delta.
	Settlement StageReward(tinyxml2::XMLDocument& doc, Award event, int native = 0);
	Settlement StageReward(tinyxml2::XMLDocument& doc, std::string_view trustedKey);
}
