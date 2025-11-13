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
	return std::max(SLOPE_OF_GAME_SPEED_INCREASE * (score_system->get_score()) + BASE_GAME_SPEED, MAX_GAME_SPEED);
}
