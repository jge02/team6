#pragma once

#include "common.hpp"
#include "components.hpp"

#include <random>

class ParticleSystem {
public:
	ParticleSystem();
	void update(float elapsed_ms);

	// Helper to configure emitters without exposing implementation details
	static void applyPreset(ParticleEmitter& emitter, ParticleEmitterPreset preset);

private:
	void updateEmitter(Entity entity, ParticleEmitter& emitter, float elapsed_ms);
	void spawnParticle(ParticleEmitter& emitter, const vec2& emitter_position, const vec2& facing_dir);
	vec2 rotate2D(const vec2& v, float radians) const;
	float random_range(float min_value, float max_value);

	std::default_random_engine rng;
	std::uniform_real_distribution<float> zero_to_one;
};
