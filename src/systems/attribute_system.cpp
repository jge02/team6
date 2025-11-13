#include "spawning_system.hpp"
#include "game_config.hpp"
#include <cmath>
#include "attribute_system.hpp"

using namespace GameConfig;

AttributeSystem::AttributeSystem() {
}

AttributeSystem::~AttributeSystem() {
}

float AttributeSystem::update_spawn_rate(ScoreSystem* score_system)
{
	return std::min(SLOPE_OF_SPAWN_SPEED_INCREASE * (score_system->get_score()) + BASE_SPAWN_SPEED, MAX_SPAWN_SPEED);
}
