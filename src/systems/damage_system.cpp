#include "damage_system.hpp"
#include "audio_system.hpp"
#include "score_system.hpp"
#include "tiny_ecs_registry.hpp"
#include "components.hpp"
#include "game_config.hpp"

using namespace GameConfig;

DamageSystem::DamageSystem() = default;

DamageSystem::~DamageSystem() = default;

// Helper function to handle bullet ricochet logic
bool DamageSystem::try_bullet_ricochet(Entity bullet_entity, Entity armored_entity, 
                                        vec2 collision_normal, int colliding_edge_index)
{
	if (!registry.bullets.has(bullet_entity) || !registry.armors.has(armored_entity)) {
		return false;
	}
	
	Bullet& bullet = registry.bullets.get(bullet_entity);
	
	// Check if this is the same edge the bullet just ricocheted from (prevent jittering)
	if (bullet.last_ricochet_entity == armored_entity && 
	    bullet.last_ricochet_edge_index == colliding_edge_index &&
	    colliding_edge_index != -1) {
		return true; // Skip
	}
	
	if (!registry.motions.has(bullet_entity)) {
		return false;
	}
	
	Motion& bullet_motion = registry.motions.get(bullet_entity);
	
	// Ensure collision normal is valid and normalized
	const float normal_length_sq = glm::dot(collision_normal, collision_normal);
	if (normal_length_sq < 0.0001f) {
		return false; // invalid normal
	}
	// Normalize if not already normalized (good practice)
	if (normal_length_sq < 0.99f || normal_length_sq > 1.01f) {
		collision_normal = glm::normalize(collision_normal);
	}
	
	// Calculate incident angle using dot product
	const float velocity_length = glm::length(bullet_motion.velocity);
	if (velocity_length < 0.0001f) {
		return false; // zero velocity
	}
	
	const vec2 velocity_dir = bullet_motion.velocity / velocity_length;
	const float cos_incident_angle = abs(glm::dot(velocity_dir, collision_normal));
	const float incident_angle_deg = acos(glm::clamp(cos_incident_angle, 0.0f, 1.0f)) * (180.0f / M_PI);
	
	// Ricochet if incident angle is GREATER than threshold
	if (incident_angle_deg > BULLET_RICOCHET_ANGLE_DEG) {
		// Reflect the velocity vector: v' = v - 2(v·n)n
		const float dot_vn = glm::dot(bullet_motion.velocity, collision_normal);
		bullet_motion.velocity -= 2.0f * dot_vn * collision_normal;
		
		// Update bullet angle to match new velocity direction
		bullet_motion.angle = atan2f(bullet_motion.velocity.y, bullet_motion.velocity.x);
		
		// Store ricochet information to prevent immediate re-collision
		bullet.last_ricochet_entity = armored_entity;
		bullet.last_ricochet_edge_index = colliding_edge_index;
		
		return true; // Ricochet!
	}
	
	return false; // No ricochet
}

void DamageSystem::handle_damage_collisions(AudioSystem* audio_system, ScoreSystem* score_system)
{
	auto& collisionsRegistry = registry.collisions;
	
	for (uint i = 0; i < collisionsRegistry.components.size(); i++) {
		Entity entity = collisionsRegistry.entities[i];
		Entity entity_other = collisionsRegistry.components[i].other;
		Collision& collision = collisionsRegistry.components[i];

		// Determine which is bullet and which is target
		Entity bullet_entity = Entity();
		Entity target_entity = Entity();
		vec2 collision_normal = vec2(0);
		int colliding_edge_index = -1;
		
		if (registry.bullets.has(entity) && registry.survivables.has(entity_other)) {
			bullet_entity = entity;
			target_entity = entity_other;
			collision_normal = collision.collision_normals.second;
			colliding_edge_index = collision.edge_index_other;
		}
		else if (registry.survivables.has(entity) && registry.bullets.has(entity_other)) {
			bullet_entity = entity_other;
			target_entity = entity;
			collision_normal = collision.collision_normals.first;
			colliding_edge_index = collision.edge_index_entity;
		}
		else if ((registry.deadlys.has(entity) && registry.players.has(entity_other)) ||
		         (registry.players.has(entity) && registry.deadlys.has(entity_other))) {
			// Deadly collision with player
			Entity player = registry.players.has(entity) ? entity : entity_other;
			handle_entity_death(player, audio_system, score_system);
			continue;
		}
		else {
			continue; // No relevant collision
		}
		
		// Handle bullet collision
		Bullet& bullet = registry.bullets.get(bullet_entity);
		
		// Skip if bullet is hitting its owner
		if (bullet.owner == target_entity) {
			continue;
		}
		
		// Try ricochet if target has armor
		if (try_bullet_ricochet(bullet_entity, target_entity, collision_normal, colliding_edge_index)) {
			continue; // Ricochet!
		}
		
		// Apply damage
		Survivable& survivable = registry.survivables.get(target_entity);
		survivable.health -= bullet.damage;
		
		// Remove the bullet
		registry.remove_all_components_of(bullet_entity);
		
		// Check if entity died
		if (survivable.health <= 0) {
			handle_entity_death(target_entity, audio_system, score_system);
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
