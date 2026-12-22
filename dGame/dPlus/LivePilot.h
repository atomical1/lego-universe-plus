#pragma once

#include <string_view>
class Entity;

namespace Plus::LivePilot {
	void Register();
	bool OnChoice(Entity* player, int button, std::u16string_view option, std::u16string_view identifier);
	bool Active(const Entity* player);
	void Pause(Entity* player);
	void Describe(Entity* player);
}
