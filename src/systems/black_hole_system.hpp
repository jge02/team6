#pragma once

#include "common.hpp"
#include "components.hpp"

class DamageSystem;
class AudioSystem;
class ScoreSystem;

class DamageSystem;

class BlackHoleSystem {
public:
	void update(float elapsed_ms);
	void set_dependencies(DamageSystem* damage_system_ptr, AudioSystem* audio_system_ptr, ScoreSystem* score_system_ptr);

private:
	void apply_force(BlackHole& hole, const vec2& hole_pos, Entity target, float dt);
	void apply_damage(BlackHole& hole, Entity target);

	DamageSystem* damage_system = nullptr;
	AudioSystem* audio_system = nullptr;
	ScoreSystem* score_system = nullptr;
};
