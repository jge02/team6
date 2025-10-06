#include "spawning_system.hpp"
#include "world_init.hpp"
#include "render_system.hpp"
#include "tiny_ecs_registry.hpp"
#include "game_config.hpp"
#include <cmath>

using namespace GameConfig;

extern ECSRegistry registry;

SpawningSystem::SpawningSystem(std::default_random_engine* rng)
    : next_cruiser_spawn(0.f)
    , next_fish_spawn(0.f)
    , rng(rng)
    , uniform_dist(0.f, 1.f) {
}

void SpawningSystem::update_spawning(float elapsed_ms, RenderSystem* renderer, float current_speed,
                                      float window_width_px, float window_height_px) {
    spawn_cruisers(elapsed_ms, renderer, current_speed, window_width_px, window_height_px);
    spawn_fish(elapsed_ms, renderer, current_speed, window_width_px, window_height_px);
}

void SpawningSystem::spawn_cruisers(float elapsed_ms, RenderSystem* renderer, float current_speed,
                                     float window_width_px, float window_height_px) {
    next_cruiser_spawn -= elapsed_ms * current_speed;
    
    if (registry.deadlys.components.size() <= MAX_NUM_CRUISERS && next_cruiser_spawn < 0.f) {
        // Reset timer with some randomness
        next_cruiser_spawn = (CRUISER_SPAWN_DELAY_MS / 2) + uniform_dist(*rng) * (CRUISER_SPAWN_DELAY_MS / 2);
        
        // Create cruiser with random initial position, moving top to bottom
        float spawn_x = 50.f + uniform_dist(*rng) * (window_width_px - 100.f);
        float spawn_y = -OFFSCREEN_SPAWN_OFFSET;
        Entity cruiser = createCruiser(renderer, vec2(spawn_x, spawn_y));
        
        if (registry.motions.has(cruiser)) {
            Motion& motion = registry.motions.get(cruiser);
            motion.velocity = { 0.f, CRUISER_MOVE_SPEED };
            motion.angle = -M_PI / 2.0f;
        }
        
        // Add gun point component to the cruiser
        GunPoint& gunPoint = registry.gunPoints.emplace(cruiser);
        gunPoint.position = CRUISER_GUNPOINT_OFFSET;
        gunPoint.angle = 0.f;
    }
}

void SpawningSystem::spawn_fish(float elapsed_ms, RenderSystem* renderer, float current_speed,
                                 float window_width_px, float window_height_px) {
    next_fish_spawn -= elapsed_ms * current_speed;
    
    if (registry.eatables.components.size() <= MAX_NUM_FISH && next_fish_spawn < 0.f) {
        // Reset timer with some randomness
        next_fish_spawn = (FISH_SPAWN_DELAY_MS / 2) + uniform_dist(*rng) * (FISH_SPAWN_DELAY_MS / 2);
        
        // Create fish spawning from top, moving downward
        float spawn_x = 50.f + uniform_dist(*rng) * (window_width_px - 100.f);
        float spawn_y = -OFFSCREEN_SPAWN_OFFSET;
        Entity fish = createFish(renderer, vec2(spawn_x, spawn_y));
        
        if (registry.motions.has(fish)) {
            Motion& motion = registry.motions.get(fish);
            motion.velocity = { 0.f, FISH_MOVE_SPEED };
            motion.angle = -M_PI / 2.0f;
        }
    }
}
