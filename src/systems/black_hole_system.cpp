#include "black_hole_system.hpp"

#include "damage_system.hpp"
#include "game_config.hpp"
#include "tiny_ecs_registry.hpp"

#include <algorithm>
#include <cmath>

using namespace GameConfig;

extern ECSRegistry registry;
extern Debug debugging;

void BlackHoleSystem::set_dependencies(DamageSystem* damage_system_ptr, AudioSystem* audio_system_ptr, ScoreSystem* score_system_ptr)
{
	damage_system = damage_system_ptr;
	audio_system = audio_system_ptr;
	score_system = score_system_ptr;
}

void BlackHoleSystem::update(float elapsed_ms)
{
	if (registry.blackHoles.components.empty())
		return;

	const float dt = elapsed_ms / 1000.f;

	for (int i = (int)registry.blackHoles.components.size() - 1; i >= 0; --i) {
		Entity hole_entity = registry.blackHoles.entities[i];

		if (!registry.motions.has(hole_entity)) {
			registry.blackHoles.remove(hole_entity);
			continue;
		}

		BlackHole& hole = registry.blackHoles.components[i];
		hole.elapsed_ms += elapsed_ms;

		if (hole.elapsed_ms >= hole.duration_ms) {
			if (hole.particle_emitter != Entity()) {
				registry.remove_all_components_of(hole.particle_emitter);
				hole.particle_emitter = Entity();
			}

			registry.remove_all_components_of(hole_entity);
			continue;
		}

		Motion& hole_motion = registry.motions.get(hole_entity);
		hole_motion.angle += BLACK_HOLE_ROTATION_SPEED * dt;
		const vec2 hole_pos = hole_motion.position;

		for (Entity player : registry.players.entities) {
			if (registry.deathTimers.has(player))
				continue;
			apply_force(hole, hole_pos, player, dt);
		}

		for (Entity enemy : registry.enemies.entities) {
			if (registry.deathTimers.has(enemy))
				continue;
			apply_force(hole, hole_pos, enemy, dt);
		}
	}
}

void BlackHoleSystem::apply_force(BlackHole& hole, const vec2& hole_pos, Entity target, float dt)
{
	if (registry.bosses.has(target) || registry.bossmodules.has(target))
		return;

	if (!registry.motions.has(target))
		return;

	Motion& motion = registry.motions.get(target);
	vec2 to_hole = hole_pos - motion.position;
	float distance_sq = glm::dot(to_hole, to_hole);

	if (distance_sq < 0.0001f)
		return;

	float distance = sqrt(distance_sq);
	if (distance > hole.radius)
		return;

	if (distance <= hole.damage_radius) {
		apply_damage(hole, target);
	}

	float clamped_distance = std::max(distance, BLACK_HOLE_MIN_DISTANCE);
	vec2 dir = to_hole / clamped_distance;

	float accel_mag = hole.strength / (clamped_distance * clamped_distance);
	if (registry.enemies.has(target))
		accel_mag *= BLACK_HOLE_ENEMY_FORCE_SCALE;
	else if (registry.players.has(target))
		accel_mag *= BLACK_HOLE_PLAYER_FORCE_SCALE;
	accel_mag = std::min(accel_mag, BLACK_HOLE_MAX_ACCELERATION);

	motion.velocity += dir * accel_mag * dt;

	float radial_velocity = glm::dot(motion.velocity, dir);
	if (radial_velocity < 0.f) {
		float damping = std::min(1.f, BLACK_HOLE_RADIAL_DAMPING * dt);
		motion.velocity -= dir * (radial_velocity * damping);
	}
}

void BlackHoleSystem::apply_damage(BlackHole& hole, Entity target)
{
	unsigned int id = (unsigned int)target;
	const float current_time = hole.elapsed_ms;
	if (hole.damage_cooldowns.count(id) > 0 && hole.damage_cooldowns[id] > current_time)
		return;

	if (registry.invincibles.has(target)) {
		const Invincible& inv = registry.invincibles.get(target);
		if (inv.enabled)
			return;
	}

	bool can_damage = registry.players.has(target) || registry.enemies.has(target);
	if (!can_damage)
		return;

	hole.damage_cooldowns[id] = current_time + BLACK_HOLE_DAMAGE_INTERVAL_MS;

	if (damage_system != nullptr)
		damage_system->apply_direct_damage(target, 1, audio_system, score_system);
}
