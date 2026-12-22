#pragma once
#include <string>

class Entity;
namespace Plus::LiveConcert {
	void Register();
	void OnBuilt(Entity* instrument, Entity* builder);
}
