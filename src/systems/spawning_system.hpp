#pragma once

#include "common.hpp"
#include "tiny_ecs.hpp"
#include <random>

class RenderSystem;

// System responsible for spawning entities (enemies, powerups, etc.)
class SpawningSystem {
public:
    SpawningSystem(std::default_random_engine* rng);
    
    void update_spawning(float elapsed_ms, RenderSystem* renderer, float current_speed, 
                         float window_width_px, float window_height_px);
    
private:
    void spawn_cruisers(float elapsed_ms, RenderSystem* renderer, float current_speed,
                        float window_width_px, float window_height_px);
    void spawn_fish(float elapsed_ms, RenderSystem* renderer, float current_speed,
                    float window_width_px, float window_height_px);
    
    // Spawn timers
    float next_cruiser_spawn;
    float next_fish_spawn;
    
    std::default_random_engine* rng;
    std::uniform_real_distribution<float> uniform_dist;
};
