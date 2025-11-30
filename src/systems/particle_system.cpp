#include "particle_system.hpp"

#include "tiny_ecs_registry.hpp"

#include <algorithm>
#include <cmath>
#include <random>
#include <vector>

using namespace GameConfig;

extern ECSRegistry registry;
extern Debug debugging;

namespace {
	constexpr float DEG2RAD = 3.14159265358979323846f / 180.f;
}

ParticleSystem::ParticleSystem()
	: rng(std::random_device{}())
	, zero_to_one(0.f, 1.f) {}

void ParticleSystem::update(float elapsed_ms)
{
	if (debugging.in_freeze_mode || registry.particleEmitters.components.empty())
		return;

	std::vector<Entity> emitters_to_destroy;
	for (size_t i = 0; i < registry.particleEmitters.components.size(); ++i) {
		Entity entity = registry.particleEmitters.entities[i];
		if (!registry.motions.has(entity))
			continue;

		ParticleEmitter& emitter = registry.particleEmitters.components[i];
		updateEmitter(entity, emitter, elapsed_ms);

		if (emitter.auto_destroy_when_empty && !emitter.enabled && emitter.particles.empty()) {
			emitters_to_destroy.push_back(entity);
		}
	}

	for (Entity emitter_entity : emitters_to_destroy) {
		if (registry.particleEmitters.has(emitter_entity)) {
			registry.remove_all_components_of(emitter_entity);
		}
	}
}

void ParticleSystem::applyPreset(ParticleEmitter& emitter, ParticleEmitterPreset preset)
{
	emitter.preset = preset;
	emitter.particles.clear();
	switch (preset) {
	case ParticleEmitterPreset::DriftThruster:
		emitter.max_particles = PARTICLE_SYSTEM_MAX_BATCH;
		emitter.emission_rate = DRIFT_PARTICLE_RATE;
		emitter.min_lifetime_ms = DRIFT_PARTICLE_MIN_LIFE_MS;
		emitter.max_lifetime_ms = DRIFT_PARTICLE_MAX_LIFE_MS;
		emitter.min_speed = DRIFT_PARTICLE_MIN_SPEED;
		emitter.max_speed = DRIFT_PARTICLE_MAX_SPEED;
		emitter.start_size = DRIFT_PARTICLE_START_SIZE;
		emitter.end_size = DRIFT_PARTICLE_END_SIZE;
		emitter.start_color = DRIFT_PARTICLE_COLOR_START;
		emitter.end_color = DRIFT_PARTICLE_COLOR_END;
		emitter.start_alpha = DRIFT_PARTICLE_START_ALPHA;
		emitter.end_alpha = DRIFT_PARTICLE_END_ALPHA;
		emitter.align_to_owner_angle = true;
		emitter.align_to_owner_velocity = false;
		emitter.base_direction = vec2(-1.f, 0.f);
		emitter.direction_spread_deg = 28.f;
		emitter.spawn_radius = 16.f;
		emitter.drag = 2.4f;
		emitter.radial_pull = 0.f;
		emitter.swirl_strength = 0.f;
		emitter.orbit_mode = false;
		break;
	case ParticleEmitterPreset::BlackHoleSingularity:
		emitter.max_particles = PARTICLE_SYSTEM_MAX_BATCH;
		emitter.emission_rate = BLACK_HOLE_PARTICLE_RATE;
		emitter.min_lifetime_ms = BLACK_HOLE_PARTICLE_MIN_LIFE_MS;
		emitter.max_lifetime_ms = BLACK_HOLE_PARTICLE_MAX_LIFE_MS;
		emitter.min_speed = BLACK_HOLE_PARTICLE_MIN_SPEED;
		emitter.max_speed = BLACK_HOLE_PARTICLE_MAX_SPEED;
		emitter.start_size = BLACK_HOLE_PARTICLE_START_SIZE;
		emitter.end_size = BLACK_HOLE_PARTICLE_END_SIZE;
		emitter.start_color = BLACK_HOLE_PARTICLE_COLOR_START;
		emitter.end_color = BLACK_HOLE_PARTICLE_COLOR_END;
		emitter.start_alpha = BLACK_HOLE_PARTICLE_START_ALPHA;
		emitter.end_alpha = BLACK_HOLE_PARTICLE_END_ALPHA;
		emitter.align_to_owner_angle = false;
		emitter.align_to_owner_velocity = false;
		emitter.base_direction = vec2(0.f, -1.f);
		emitter.direction_spread_deg = 8.f;
		emitter.spawn_radius = BLACK_HOLE_PARTICLE_BASE_SPAWN_RADIUS;
		emitter.drag = 0.05f;
		emitter.radial_pull = BLACK_HOLE_PARTICLE_PULL;
		emitter.swirl_strength = BLACK_HOLE_PARTICLE_SWIRL;
		emitter.orbit_mode = true;
		emitter.auto_destroy_when_empty = true;
		break;
	case ParticleEmitterPreset::SniperMuzzleFlash:
		emitter.max_particles = PARTICLE_SYSTEM_MAX_BATCH;
		emitter.emission_rate = SNIPER_FLASH_PARTICLE_RATE;
		emitter.min_lifetime_ms = SNIPER_FLASH_PARTICLE_MIN_LIFE_MS;
		emitter.max_lifetime_ms = SNIPER_FLASH_PARTICLE_MAX_LIFE_MS;
		emitter.min_speed = SNIPER_FLASH_PARTICLE_MIN_SPEED;
		emitter.max_speed = SNIPER_FLASH_PARTICLE_MAX_SPEED;
		emitter.start_size = SNIPER_FLASH_PARTICLE_START_SIZE;
		emitter.end_size = SNIPER_FLASH_PARTICLE_END_SIZE;
		emitter.start_color = SNIPER_FLASH_PARTICLE_COLOR_START;
		emitter.end_color = SNIPER_FLASH_PARTICLE_COLOR_END;
		emitter.start_alpha = SNIPER_FLASH_PARTICLE_START_ALPHA;
		emitter.end_alpha = SNIPER_FLASH_PARTICLE_END_ALPHA;
		emitter.align_to_owner_angle = true;
		emitter.align_to_owner_velocity = false;
		emitter.base_direction = vec2(1.f, 0.f);
		emitter.direction_spread_deg = SNIPER_FLASH_PARTICLE_SPREAD_DEG;
		emitter.spawn_radius = SNIPER_FLASH_PARTICLE_SPAWN_RADIUS;
		emitter.drag = SNIPER_FLASH_PARTICLE_DRAG;
		emitter.radial_pull = 0.f;
		emitter.swirl_strength = 0.f;
		emitter.orbit_mode = false;
		break;
	case ParticleEmitterPreset::SniperTrail:
		emitter.max_particles = PARTICLE_SYSTEM_MAX_BATCH;
		emitter.emission_rate = SNIPER_TRAIL_PARTICLE_RATE;
		emitter.min_lifetime_ms = SNIPER_TRAIL_PARTICLE_MIN_LIFE_MS;
		emitter.max_lifetime_ms = SNIPER_TRAIL_PARTICLE_MAX_LIFE_MS;
		emitter.min_speed = SNIPER_TRAIL_PARTICLE_MIN_SPEED;
		emitter.max_speed = SNIPER_TRAIL_PARTICLE_MAX_SPEED;
		emitter.start_size = SNIPER_TRAIL_PARTICLE_START_SIZE;
		emitter.end_size = SNIPER_TRAIL_PARTICLE_END_SIZE;
		emitter.start_color = SNIPER_TRAIL_PARTICLE_COLOR_START;
		emitter.end_color = SNIPER_TRAIL_PARTICLE_COLOR_END;
		emitter.start_alpha = SNIPER_TRAIL_PARTICLE_START_ALPHA;
		emitter.end_alpha = SNIPER_TRAIL_PARTICLE_END_ALPHA;
		emitter.align_to_owner_angle = false;
		emitter.align_to_owner_velocity = true;
		emitter.base_direction = vec2(-1.f, 0.f);
		emitter.direction_spread_deg = SNIPER_TRAIL_PARTICLE_SPREAD_DEG;
		emitter.spawn_radius = SNIPER_TRAIL_PARTICLE_SPAWN_RADIUS;
		emitter.drag = SNIPER_TRAIL_PARTICLE_DRAG;
		emitter.radial_pull = 0.f;
		emitter.swirl_strength = 0.f;
		emitter.orbit_mode = false;
		emitter.auto_destroy_when_empty = false;
		break;
	case ParticleEmitterPreset::EnemyDamageBurst:
		emitter.max_particles = ENEMY_DAMAGE_PARTICLE_MAX_COUNT;
		emitter.emission_rate = ENEMY_DAMAGE_PARTICLE_RATE;
		emitter.min_lifetime_ms = ENEMY_DAMAGE_PARTICLE_MIN_LIFE_MS;
		emitter.max_lifetime_ms = ENEMY_DAMAGE_PARTICLE_MAX_LIFE_MS;
		emitter.min_speed = ENEMY_DAMAGE_PARTICLE_MIN_SPEED;
		emitter.max_speed = ENEMY_DAMAGE_PARTICLE_MAX_SPEED;
		emitter.start_size = ENEMY_DAMAGE_PARTICLE_START_SIZE;
		emitter.end_size = ENEMY_DAMAGE_PARTICLE_END_SIZE;
		emitter.start_color = ENEMY_DAMAGE_PARTICLE_COLOR_START;
		emitter.end_color = ENEMY_DAMAGE_PARTICLE_COLOR_END;
		emitter.start_alpha = ENEMY_DAMAGE_PARTICLE_START_ALPHA;
		emitter.end_alpha = ENEMY_DAMAGE_PARTICLE_END_ALPHA;
		emitter.align_to_owner_angle = false;
		emitter.align_to_owner_velocity = false;
		emitter.base_direction = vec2(-1.f, 0.f);
		emitter.direction_spread_deg = ENEMY_DAMAGE_PARTICLE_SPREAD_DEG;
		emitter.spawn_radius = ENEMY_DAMAGE_PARTICLE_SPAWN_RADIUS;
		emitter.drag = ENEMY_DAMAGE_PARTICLE_DRAG;
		emitter.radial_pull = 0.f;
		emitter.swirl_strength = 0.f;
		emitter.orbit_mode = false;
		emitter.auto_destroy_when_empty = false;
		break;
		case ParticleEmitterPreset::EnemyShellTrail:
		emitter.max_particles = PARTICLE_SYSTEM_MAX_BATCH;
		emitter.emission_rate = ENEMY_TRAIL_PARTICLE_RATE;
		emitter.min_lifetime_ms = ENEMY_TRAIL_PARTICLE_MIN_LIFE_MS;
		emitter.max_lifetime_ms = ENEMY_TRAIL_PARTICLE_MAX_LIFE_MS;
		emitter.min_speed = ENEMY_TRAIL_PARTICLE_MIN_SPEED;
		emitter.max_speed = ENEMY_TRAIL_PARTICLE_MAX_SPEED;
		emitter.start_size = ENEMY_TRAIL_PARTICLE_START_SIZE;
		emitter.end_size = ENEMY_TRAIL_PARTICLE_END_SIZE;
		emitter.start_color = ENEMY_TRAIL_PARTICLE_COLOR_START;
		emitter.end_color = ENEMY_TRAIL_PARTICLE_COLOR_END;
		emitter.start_alpha = ENEMY_TRAIL_PARTICLE_START_ALPHA;
		emitter.end_alpha = ENEMY_TRAIL_PARTICLE_END_ALPHA;
		emitter.align_to_owner_angle = false;
		emitter.align_to_owner_velocity = true;
		emitter.base_direction = vec2(-1.f, 0.f);
		emitter.direction_spread_deg = ENEMY_TRAIL_PARTICLE_SPREAD_DEG;
		emitter.spawn_radius = ENEMY_TRAIL_PARTICLE_SPAWN_RADIUS;
		emitter.drag = ENEMY_TRAIL_PARTICLE_DRAG;
		emitter.radial_pull = 0.f;
		emitter.swirl_strength = 0.f;
		emitter.orbit_mode = false;
		emitter.auto_destroy_when_empty = false;
		break;
	default:
		break;
	}

	emitter.particles.reserve(emitter.max_particles);
}

void ParticleSystem::updateEmitter(Entity entity, ParticleEmitter& emitter, float elapsed_ms)
{
	const Motion& emitter_motion = registry.motions.get(entity);
	vec2 origin = emitter_motion.position;
	float dt = elapsed_ms / 1000.f;

	vec2 facing = emitter.base_direction;
	if (registry.motions.has(emitter.owner)) {
		const Motion& owner_motion = registry.motions.get(emitter.owner);
		if (emitter.align_to_owner_velocity) {
			vec2 vel = owner_motion.velocity;
			if (length(vel) > 1.f)
				facing = normalize(vel);
		}
		if (emitter.align_to_owner_angle) {
			float c = cos(owner_motion.angle);
			float s = sin(owner_motion.angle);
			vec2 dir = emitter.base_direction;
			facing = { dir.x * c - dir.y * s, dir.x * s + dir.y * c };
		}
	}
	else if (emitter.align_to_owner_angle) {
		float c = cos(emitter_motion.angle);
		float s = sin(emitter_motion.angle);
		vec2 dir = emitter.base_direction;
		facing = { dir.x * c - dir.y * s, dir.x * s + dir.y * c };
	}

	if (length(facing) < 0.001f)
		facing = vec2(-1.f, 0.f);
	else
		facing = normalize(facing);

	if (emitter.enabled) {
		emitter.emission_accumulator += emitter.emission_rate * dt;
	}

	size_t available = emitter.max_particles > emitter.particles.size()
		? emitter.max_particles - emitter.particles.size()
		: 0;

	int spawn_amount = static_cast<int>(std::min<float>((float)available, floor(emitter.emission_accumulator)));
	if (spawn_amount > 0) {
		emitter.emission_accumulator -= spawn_amount;
		for (int i = 0; i < spawn_amount; ++i) {
			spawnParticle(emitter, origin, facing);
		}
	}

	for (size_t i = 0; i < emitter.particles.size();) {
		ParticleState& particle = emitter.particles[i];
		particle.remaining_ms -= elapsed_ms;
		if (particle.remaining_ms <= 0.f) {
			particle = std::move(emitter.particles.back());
			emitter.particles.pop_back();
			continue;
		}

		vec2 accel = emitter.acceleration;
		if (emitter.radial_pull != 0.f) {
			vec2 dir = origin - particle.position;
			float dist = std::max(12.f, length(dir));
			vec2 dir_norm = dir / dist;
			accel += dir_norm * emitter.radial_pull;
			if (emitter.swirl_strength != 0.f) {
				vec2 tangent = { -dir_norm.y, dir_norm.x };
				accel += tangent * emitter.swirl_strength;
			}
		}

		particle.velocity += accel * dt;
		if (emitter.drag > 0.f) {
			float drag_factor = std::max(0.f, 1.f - emitter.drag * dt);
			particle.velocity *= drag_factor;
		}
		particle.position += particle.velocity * dt;
		particle.rotation += particle.rotation_speed * dt;

		if (emitter.orbit_mode && particle.radial_distance > 0.f) {
			float angle = atan2(particle.position.y - origin.y, particle.position.x - origin.x);
			angle += particle.angular_velocity * dt;
			particle.radial_distance = std::max(0.f, particle.radial_distance - particle.radial_shrink_rate * elapsed_ms);
			vec2 orbit = { cos(angle), sin(angle) };
			particle.position = origin + orbit * particle.radial_distance;
		}

		float progress = 1.f - (particle.remaining_ms / particle.lifetime_ms);
		progress = std::max(0.f, std::min(1.f, progress));
		particle.current_size = particle.start_size + (particle.end_size - particle.start_size) * progress;
		particle.current_color = particle.start_color + (particle.end_color - particle.start_color) * progress;
		particle.current_alpha = particle.start_alpha + (particle.end_alpha - particle.start_alpha) * progress;
		++i;
	}
}

void ParticleSystem::spawnParticle(ParticleEmitter& emitter, const vec2& emitter_position, const vec2& facing_dir)
{
	if (emitter.particles.size() >= emitter.max_particles)
		return;

	ParticleState particle;
	float lifetime = random_range(emitter.min_lifetime_ms, emitter.max_lifetime_ms);
	particle.lifetime_ms = lifetime;
	particle.remaining_ms = lifetime;
	particle.start_size = emitter.start_size;
	particle.end_size = emitter.end_size;
	particle.start_color = emitter.start_color;
	particle.end_color = emitter.end_color;
	particle.start_alpha = emitter.start_alpha;
	particle.end_alpha = emitter.end_alpha;
	particle.current_size = emitter.start_size;
	particle.current_color = emitter.start_color;
	particle.current_alpha = emitter.start_alpha;

	float spread_angle = ((zero_to_one(rng) * 2.f) - 1.f) * emitter.direction_spread_deg * DEG2RAD;
	vec2 direction = rotate2D(facing_dir, spread_angle);
	float speed = random_range(emitter.min_speed, emitter.max_speed);
	particle.velocity = direction * speed;

	if (emitter.spawn_radius > 0.f) {
		float radius = zero_to_one(rng) * emitter.spawn_radius;
		float angle = zero_to_one(rng) * 2.f * (float)M_PI;
		vec2 offset = { cos(angle) * radius, sin(angle) * radius };
		particle.position = emitter_position + offset;
		if (emitter.orbit_mode) {
			particle.radial_distance = radius;
			particle.radial_shrink_rate = radius / std::max(1.f, particle.lifetime_ms);
			particle.angular_velocity = (speed / std::max(20.f, radius)) * (((int)(zero_to_one(rng) * 10) % 2 == 0) ? 1.f : -1.f);
		} else {
			particle.radial_distance = 0.f;
			particle.radial_shrink_rate = 0.f;
			particle.angular_velocity = 0.f;
		}
	}
	else {
		particle.position = emitter_position;
		particle.radial_distance = 0.f;
		particle.radial_shrink_rate = 0.f;
		particle.angular_velocity = 0.f;
	}

	particle.rotation = random_range(-M_PI, M_PI);
	particle.rotation_speed = random_range(-6.f, 6.f);

	emitter.particles.push_back(particle);
}

vec2 ParticleSystem::rotate2D(const vec2& v, float radians) const
{
	float c = cos(radians);
	float s = sin(radians);
	return vec2(v.x * c - v.y * s, v.x * s + v.y * c);
}

float ParticleSystem::random_range(float min_value, float max_value)
{
	return min_value + (max_value - min_value) * zero_to_one(rng);
}
