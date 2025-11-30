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

		Motion& hole_motion = registry.motions.get(hole_entity);
		vec2 collapse_base = hole.base_scale;
		if (collapse_base.x == 0.f && collapse_base.y == 0.f)
			collapse_base = hole_motion.scale;

		float collapse_duration = BLACK_HOLE_COLLAPSE_DURATION_MS;
		float collapse_start = std::max(0.f, hole.duration_ms - collapse_duration);
		if (!hole.collapsing && collapse_duration > 0.f && hole.elapsed_ms >= collapse_start)
			hole.collapsing = true;

		float remaining_ms = std::max(0.f, hole.duration_ms - hole.elapsed_ms);
	if (hole.collapsing && remaining_ms <= 0.f) {
			float current_radius = std::max(std::abs(hole_motion.scale.x), std::abs(hole_motion.scale.y));
			float cleanup_radius = current_radius * BLACK_HOLE_COLLAPSE_CLEANUP_RADIUS_FACTOR;
			if (cleanup_radius < BLACK_HOLE_COLLAPSE_CLEANUP_MIN_RADIUS)
				cleanup_radius = BLACK_HOLE_COLLAPSE_CLEANUP_MIN_RADIUS;
			float cleanup_radius_sq = cleanup_radius * cleanup_radius;
			// Only clear shells that are effectively touching the last bit of the collapse sprite.
			auto shells_to_clear = registry.shells.entities;
			for (Entity shell : shells_to_clear) {
				if (!registry.shells.has(shell))
					continue;
				if (!registry.motions.has(shell))
					continue;
				const Motion& shell_motion = registry.motions.get(shell);
				vec2 diff = shell_motion.position - hole_motion.position;
				if (glm::dot(diff, diff) <= cleanup_radius_sq)
					registry.remove_all_components_of(shell);
			}

			if (hole.particle_emitter != Entity()) {
				registry.remove_all_components_of(hole.particle_emitter);
				hole.particle_emitter = Entity();
			}

			registry.remove_all_components_of(hole_entity);
			continue;
		}

		float active_duration = std::max(0.f, hole.duration_ms - collapse_duration);
		if (hole.collapsing && collapse_duration > 0.f) {
			float ratio = remaining_ms / collapse_duration;
			if (ratio < 0.f)
				ratio = 0.f;
			else if (ratio > 1.f)
				ratio = 1.f;
			float swell = 1.f + 0.4f * (1.f - ratio);
			float final_factor = swell * ratio;
			hole_motion.scale = collapse_base * final_factor;
			if (hole.particle_emitter != Entity() && registry.particleEmitters.has(hole.particle_emitter)) {
				ParticleEmitter& emitter = registry.particleEmitters.get(hole.particle_emitter);
				emitter.emission_rate = hole.base_particle_rate * (0.5f + 0.8f * ratio);
				emitter.start_size = hole.base_particle_start_size * (0.8f + 0.4f * ratio);
				emitter.end_size = hole.base_particle_end_size * (0.6f + 0.4f * ratio);
				emitter.start_alpha = hole.base_particle_start_alpha * ratio;
				emitter.end_alpha = hole.base_particle_end_alpha * ratio;
				emitter.min_speed = hole.base_particle_min_speed * (0.6f + 0.4f * ratio);
				emitter.max_speed = hole.base_particle_max_speed * (0.6f + 0.4f * ratio);
			}
		} else if (active_duration > 0.f) {
			float active_elapsed = std::min(hole.elapsed_ms, active_duration);
			float phase = active_elapsed / active_duration;
			float grow = (phase < 0.5f)
				? (phase / 0.5f)
				: (1.f - (phase - 0.5f) / 0.5f);
			float factor = 1.f + BLACK_HOLE_ACTIVE_PULSE_SCALE * grow;
			hole_motion.scale = collapse_base * factor;
			if (hole.particle_emitter != Entity() && registry.particleEmitters.has(hole.particle_emitter)) {
				ParticleEmitter& emitter = registry.particleEmitters.get(hole.particle_emitter);
				emitter.emission_rate = hole.base_particle_rate * (1.f + 0.5f * grow);
				emitter.start_size = hole.base_particle_start_size * (1.f + 0.4f * grow);
				emitter.end_size = hole.base_particle_end_size * (1.f + 0.3f * grow);
				emitter.min_speed = hole.base_particle_min_speed * (1.f + 0.8f * grow);
				emitter.max_speed = hole.base_particle_max_speed * (1.f + 0.8f * grow);
				emitter.start_alpha = hole.base_particle_start_alpha * (0.8f + 0.2f * grow);
				emitter.end_alpha = hole.base_particle_end_alpha * (0.8f + 0.2f * grow);
			}
		} else {
			hole_motion.scale = collapse_base;
			if (hole.particle_emitter != Entity() && registry.particleEmitters.has(hole.particle_emitter)) {
				ParticleEmitter& emitter = registry.particleEmitters.get(hole.particle_emitter);
				emitter.emission_rate = hole.base_particle_rate;
				emitter.start_size = hole.base_particle_start_size;
				emitter.end_size = hole.base_particle_end_size;
				emitter.min_speed = hole.base_particle_min_speed;
				emitter.max_speed = hole.base_particle_max_speed;
			}
		}

		float visual_radius = std::max(std::abs(hole_motion.scale.x), std::abs(hole_motion.scale.y));
		float visual_factor = (hole.visual_radius_factor > 0.f) ? hole.visual_radius_factor : 1.f;
		hole.radius = visual_radius / visual_factor;
		hole.damage_radius = hole.radius * hole.damage_radius_factor;
		if (hole.particle_emitter != Entity() && registry.particleEmitters.has(hole.particle_emitter)) {
			ParticleEmitter& emitter = registry.particleEmitters.get(hole.particle_emitter);
			emitter.spawn_radius = hole.radius * hole.particle_spawn_radius_factor;
		}

		hole.base_scale = collapse_base;
		hole_motion.angle += BLACK_HOLE_ROTATION_SPEED * dt;
		const vec2 hole_pos = hole_motion.position;

		// Copy entity vectors to avoid iterator invalidation when apply_force removes entities
		auto players_copy = registry.players.entities;
		for (Entity player : players_copy) {
			if (!registry.players.has(player))
				continue;
			if (registry.deathTimers.has(player))
				continue;
			apply_force(hole, hole_pos, player, dt);
		}

		auto enemies_copy = registry.enemies.entities;
		for (Entity enemy : enemies_copy) {
			if (!registry.enemies.has(enemy))
				continue;
			if (registry.deathTimers.has(enemy))
				continue;
			apply_force(hole, hole_pos, enemy, dt);
		}

		auto shells_copy = registry.shells.entities;
		for (Entity shell : shells_copy) {
			if (!registry.shells.has(shell))
				continue;
			if (registry.deathTimers.has(shell))
				continue;
			apply_force(hole, hole_pos, shell, dt);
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
	vec2 prev_velocity = motion.velocity;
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
	else if (registry.shells.has(target))
		accel_mag *= BLACK_HOLE_SHELL_FORCE_SCALE;
	if (hole.collapsing)
		accel_mag *= BLACK_HOLE_COLLAPSE_FORCE_MULT;
	accel_mag = std::min(accel_mag, BLACK_HOLE_MAX_ACCELERATION);

	motion.velocity += dir * accel_mag * dt;

	if (registry.shells.has(target) && distance < hole.radius * 0.8f) {
		if (hole.collapsing) {
			motion.velocity = dir * BLACK_HOLE_COLLAPSE_SHELL_SPEED;
			motion.angle = atan2f(motion.velocity.y, motion.velocity.x);
			return;
		}
		float speed = length(motion.velocity);
		if (speed > 0.1f) {
			vec2 current_dir = motion.velocity / speed;
			float turn_amount = std::min(1.f, BLACK_HOLE_SHELL_TURN_RATE * dt);
			vec2 curved = glm::normalize(current_dir * (1.f - turn_amount) + dir * turn_amount);
			float capped_speed = std::min(speed, BLACK_HOLE_SHELL_SPEED_CAP);
			motion.velocity = curved * capped_speed;
			motion.angle = atan2f(motion.velocity.y, motion.velocity.x);
		}
	}

	float radial_velocity = glm::dot(motion.velocity, dir);
	if (radial_velocity < 0.f) {
		float damping = std::min(1.f, BLACK_HOLE_RADIAL_DAMPING * dt);
		motion.velocity -= dir * (radial_velocity * damping);
	}

	if (!registry.shells.has(target))
		return;

	const Shell& shell = registry.shells.get(target);
	float speed = length(motion.velocity);
	if (speed > 0.1f) {
		vec2 desired_dir = motion.velocity / speed;
		float turn_amount = (hole.collapsing ? 1.f : BLACK_HOLE_SHELL_TURN_RATE * 0.5f * dt);
		if (turn_amount > 1.f)
			turn_amount = 1.f;
		vec2 blended = glm::normalize(desired_dir * (1.f - turn_amount) + desired_dir * turn_amount);
		float capped_speed = speed;
		if (capped_speed > BLACK_HOLE_SHELL_SPEED_CAP)
			capped_speed = BLACK_HOLE_SHELL_SPEED_CAP;
		motion.velocity = blended * capped_speed;
		motion.angle = atan2f(motion.velocity.y, motion.velocity.x);
	}
	else {
		motion.velocity = prev_velocity;
	}
}

void BlackHoleSystem::apply_damage(BlackHole& hole, Entity target)
{
	if (registry.shells.has(target)) {
		registry.remove_all_components_of(target);
		return;
	}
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
