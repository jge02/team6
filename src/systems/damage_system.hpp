#pragma once

#include "common.hpp"
#include "tiny_ecs.hpp"
#include "components.hpp"
#include <random>

class ECSRegistry;
class AudioSystem;
class ScoreSystem;
class RenderSystem;
class TutorialSystem;

class DamageSystem
{
public:
	DamageSystem(std::default_random_engine* rng);

	~DamageSystem();

	void handle_damage_collisions(AudioSystem* audio_system, ScoreSystem* score_system);

	void handle_entity_death(Entity entity, AudioSystem* audio_system, ScoreSystem* score_system);

	void set_renderer(RenderSystem* r) { renderer = r; }
	void set_tutorial_system(TutorialSystem* tutorial_system_ptr) { tutorial_system = tutorial_system_ptr; }
	void apply_direct_damage(Entity target, int amount, AudioSystem* audio_system, ScoreSystem* score_system);

private:
	// Helper function to calculate incident angle (deg) between shell velocity and collision normal
	float calc_incident_angle(Entity shell_entity, vec2 collision_normal);
	
	// Helper function to handle shell ricochet on armored entity
	bool handle_ricochet(Entity shell_entity, Entity armored_entity, 
	                        vec2 collision_normal, int colliding_edge_index, float incident_angle_deg);
	
	// Helper function to check if shell penetrates armor
	bool is_penetrated(Entity shell_entity, Entity target_entity, float incident_angle_deg);
	
	// Helper function to calculate shell damage
	float calc_shell_damage(const Shell& shell, bool penetrated);
	
	// Helper function to kill player entity
	void kill_player(Entity player, AudioSystem* audio_system);
	
	// Helper function to kill enemy entity
	void kill_enemy(Entity enemy, ScoreSystem* score_system, AudioSystem* audio_system);

	void spawn_enemy_hit_particles(Entity target_entity, const vec2& hit_position, const vec2& bullet_velocity);

	RenderSystem* renderer = nullptr;
	TutorialSystem* tutorial_system = nullptr;
	
	std::default_random_engine* rng;
	std::uniform_real_distribution<float> uniform_dist;
};
