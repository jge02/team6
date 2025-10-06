#pragma once

#include "common.hpp"
#include "tiny_ecs.hpp"

#include <SDL_mixer.h>

// Forward declarations
class ECSRegistry;

class DamageSystem
{
public:
	DamageSystem();
	~DamageSystem();

	void handle_damage_collisions(unsigned int& points, Mix_Chunk* player_dead_sound);

	void handle_entity_death(Entity entity, unsigned int& points, Mix_Chunk* player_dead_sound);

private:
	// Helper
	void kill_player(Entity player, Mix_Chunk* player_dead_sound);
	
	// Helper
	void kill_enemy(Entity enemy, unsigned int& points);
};
