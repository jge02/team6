#pragma once

#include "common.hpp"
#include "tiny_ecs.hpp"
#include <random>

class RenderSystem;
class AudioSystem;
struct Motion;
struct GunPoint;

class ShootingSystem {
public:
    ShootingSystem(std::default_random_engine* rng);
    
    void update_player_shooting(float elapsed_ms, Entity player, vec2 mouse_pos,
                                bool mouse_button_held, RenderSystem* renderer, AudioSystem* audio_system);
    
    void update_enemy_shooting(float elapsed_ms, Entity player, RenderSystem* renderer);
    
private:
    // Helper
    vec2 calculate_gun_world_position(const Motion& motion, const GunPoint& gunPoint);
    
    // Helper
    Entity shoot_bullet(Entity shooter, vec2 gun_world_pos, vec2 direction, 
                     float speed, float spread_deg, RenderSystem* renderer);
    
    float player_shoot_timer_ms;
    float cruiser_shoot_timer_ms;
    
    std::default_random_engine* rng;
    std::uniform_real_distribution<float> uniform_dist;
};
