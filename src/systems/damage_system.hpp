#pragma once

#include "common.hpp"
#include "tiny_ecs.hpp"

class ECSRegistry;
class AudioSystem;
class ScoreSystem;

class DamageSystem
{
public:
	DamageSystem();
	~DamageSystem();

	void handle_damage_collisions(AudioSystem* audio_system, ScoreSystem* score_system);

	void handle_entity_death(Entity entity, AudioSystem* audio_system, ScoreSystem* score_system);

private:
	// Helper
	void kill_player(Entity player, AudioSystem* audio_system);
	
	// Helper
	void kill_enemy(Entity enemy, ScoreSystem* score_system, AudioSystem* audio_system);
};
