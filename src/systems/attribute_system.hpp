#pragma once
#include "common.hpp"
#include "score_system.hpp"

class AttributeSystem {
public:
	AttributeSystem();
	~AttributeSystem();
	float update_spawn_rate(ScoreSystem* score_system);
};