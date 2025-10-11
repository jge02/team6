#include "damage_system.hpp"
#include "audio_system.hpp"
#include "score_system.hpp"
#include "tiny_ecs_registry.hpp"
#include "components.hpp"
#include "game_config.hpp"

using namespace GameConfig;

DamageSystem::DamageSystem()
{
}

DamageSystem::~DamageSystem()
{
}

void DamageSystem::handle_damage_collisions(AudioSystem* audio_system, ScoreSystem* score_system)
{
	auto& collisionsRegistry = registry.collisions;
	
	for (uint i = 0; i < collisionsRegistry.components.size(); i++) {
		Entity entity = collisionsRegistry.entities[i];
		Entity entity_other = collisionsRegistry.components[i].other;

		// Bullet collisions with entities who has Survivable component
		// Check both directions since collision is only added once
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
				handle_entity_death(entity_other, audio_system, score_system);
			}
		}
		// Check reverse direction: survivable entity vs bullet
		else if (registry.survivables.has(entity) && registry.bullets.has(entity_other)) {
			Bullet& bullet = registry.bullets.get(entity_other);
			
			// Skip if bullet is hitting its owner
			if (bullet.owner == entity) {
				continue;
			}
			
			Survivable& survivable = registry.survivables.get(entity);
			
			// Apply damage
			survivable.health -= bullet.damage;
			
			// Remove the bullet
			registry.remove_all_components_of(entity_other);
			
			// Check if entity died
			if (survivable.health <= 0) {
				handle_entity_death(entity, audio_system, score_system);
			}
		}

        // Deadly collisions with player
        // Check both directions since collision is only added once
        else if ((registry.deadlys.has(entity) && registry.players.has(entity_other)) ||
                 (registry.players.has(entity) && registry.deadlys.has(entity_other))) {
            Entity player = registry.players.has(entity) ? entity : entity_other;
            handle_entity_death(player, audio_system, score_system);
        }
	}
}

void DamageSystem::handle_entity_death(Entity entity, AudioSystem* audio_system, ScoreSystem* score_system)
{
	// Player
	if (registry.players.has(entity)) {
		kill_player(entity, audio_system);
	}
	// Enemy
	else if (registry.deadlys.has(entity)) {
		kill_enemy(entity, score_system, audio_system);
	}
}

void DamageSystem::kill_player(Entity player, AudioSystem* audio_system)
{
	if (!registry.deathTimers.has(player)) {
		registry.deathTimers.emplace(player);
		registry.lightUps.remove(player); // remove light up on death
		
		if (audio_system != nullptr) {
			audio_system->play_sound("death");
		}
		
		// Player death effects
		if (registry.motions.has(player)) {
			Motion& motion = registry.motions.get(player);
			motion.angle = (float)M_PI;
			motion.velocity = { 0.f, PLAYER_DEATH_SINK_SPEED };
		}
		
		// Ensure death color is set (insert if doesn't exist, robustness)
		if (registry.colors.has(player)) {
			registry.colors.get(player) = PLAYER_DEATH_COLOR;
		} else {
			registry.colors.emplace(player, PLAYER_DEATH_COLOR);
			registry.colors.get(player) = PLAYER_DEATH_COLOR;
		}
	}
}

void DamageSystem::kill_enemy(Entity enemy, ScoreSystem* score_system, AudioSystem* audio_system)
{
	if (audio_system != nullptr) {
		audio_system->play_sound("enemyDeath");
	}
	registry.remove_all_components_of(enemy);
	score_system->add_points(1); // Award point
}
