#pragma once

#include "common.hpp"
#include "tiny_ecs.hpp"
#include "components.hpp"
#include <random>

class RenderSystem;
class AudioSystem;
class TutorialSystem;

class ShootingSystem {
public:
    ShootingSystem(std::default_random_engine* rng);
    
    void update_player_shooting(float elapsed_ms, Entity player, vec2 mouse_pos,
                                bool mouse_button_held, RenderSystem* renderer, AudioSystem* audio_system,
                                float spread_override = -1.f);
    
    void update_enemy_shooting(float elapsed_ms, Entity player, RenderSystem* renderer);

    void set_tutorial_system(TutorialSystem* tutorial_system_ptr) { tutorial_system = tutorial_system_ptr; }
    
private:
    // Helper
    vec2 calculate_gun_world_position(const Motion& motion, const vec2& local_offset);
    
    // Helper
    Entity shoot_shell(Entity shooter, vec2 gun_world_pos, vec2 direction, 
                     const Weapon& weapon, float spread_deg, RenderSystem* renderer);
    
    float player_shoot_timer_ms;
    float cruiser_shoot_timer_ms;
    
    std::default_random_engine* rng;
    std::uniform_real_distribution<float> uniform_dist;

    TutorialSystem* tutorial_system = nullptr;
};
