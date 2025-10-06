#include "damage_system.hpp"
#include "tiny_ecs_registry.hpp"
#include "components.hpp"

/** Game Configs */
const float PLAYER_DEATH_FLOAT_SPEED = 100.f;
const vec3 PLAYER_DEATH_COLOR = { 1.f, 0.2f, 0.2f };
/* End Game Configs */

DamageSystem::DamageSystem()
{
}

DamageSystem::~DamageSystem()
{
}

void DamageSystem::handle_damage_collisions(unsigned int& points, Mix_Chunk* player_dead_sound)
{
	auto& collisionsRegistry = registry.collisions;
	
	for (uint i = 0; i < collisionsRegistry.components.size(); i++) {
		Entity entity = collisionsRegistry.entities[i];
		Entity entity_other = collisionsRegistry.components[i].other;

		// Handle bullet collisions with entities who has Survivable component
		if (registry.bullets.has(entity) && registry.survivables.has(entity_other)) {
			Bullet& bullet = registry.bullets.get(entity);
			
			// Skip if bullet is hitting its owner
			if (bullet.owner == entity_other) {
				continue;
			}
			
			Survivable& survivable = registry.survivables.get(entity_other);
			
			// Apply damage
			survivable.health -= bullet.damage;
			
			// Remove the bullet
			registry.remove_all_components_of(entity);
			
			// Check if entity died
			if (survivable.health <= 0) {
				handle_entity_death(entity_other, points, player_dead_sound);
			}
		}
	}
}

void DamageSystem::handle_entity_death(Entity entity, unsigned int& points, Mix_Chunk* player_dead_sound)
{
	// Player
	if (registry.players.has(entity)) {
		kill_player(entity, player_dead_sound);
	}
	// Enemy
	else if (registry.deadlys.has(entity)) {
		kill_enemy(entity, points);
	}
}

void DamageSystem::kill_player(Entity player, Mix_Chunk* player_dead_sound)
{
	if (!registry.deathTimers.has(player)) {
		registry.deathTimers.emplace(player);
		
		if (player_dead_sound != nullptr) {
			Mix_PlayChannel(-1, player_dead_sound, 0);
		}
		
		// Player death effects
		if (registry.motions.has(player)) {
			Motion& motion = registry.motions.get(player);
			motion.angle = (float)M_PI;
			motion.velocity = { 0.f, -PLAYER_DEATH_FLOAT_SPEED };
		}
		
		if (registry.colors.has(player)) {
			registry.colors.get(player) = PLAYER_DEATH_COLOR;
		}
	}
}

void DamageSystem::kill_enemy(Entity enemy, unsigned int& points)
{
	registry.remove_all_components_of(enemy);
	++points; // Award point
}
