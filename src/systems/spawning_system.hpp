#pragma once

#include "common.hpp"
#include "tiny_ecs.hpp"
#include <random>

class RenderSystem;
class AudioSystem;

// System responsible for spawning entities (enemies, powerups, etc.)
class SpawningSystem {
public:
    SpawningSystem(std::default_random_engine* rng);

    void set_audio_system(AudioSystem* audio) { audio_system = audio; }

    void update_spawning(float elapsed_ms, RenderSystem* renderer, float current_speed,
        float window_width, float window_height);

    // reset BOSS when restart game
    void reset_boss_cycle() {
        is_boss_fight = false;
        boss_spawned_this_cycle = false;
        next_boss_threshold = BOSS_TRIGGER_SCORE;
        current_boss = Entity();
        boss_round = 0;
    }

private:
    void spawn_cruisers(float elapsed_ms, RenderSystem* renderer, float current_speed,
        float window_width, float window_height);
    void spawn_fish(float elapsed_ms, RenderSystem* renderer, float current_speed,
        float window_width, float window_height);
    void spawn_helldog(float elapsed_ms, RenderSystem* renderer, float current_speed,
        float window_width, float window_height);

    void spawn_powerup_shield(float elapsed_ms, RenderSystem* renderer, float current_speed,
        float window_width, float window_height);
    void spawn_powerup_freeze(float elapsed_ms, RenderSystem* renderer, float current_speed,
        float window_width, float window_height);
    void spawn_powerup_gunpoint(float elapsed_ms, RenderSystem* renderer, float current_speed,
        float window_width, float window_height);

    void spawn_from_boss_generators(float elapsed_ms, RenderSystem* renderer, float current_speed);
    void spawn_black_holes_for_boss3(float elapsed_ms, RenderSystem* renderer,
        float current_speed, float window_width, float window_height);

    // Boss
    void spawn_boss(RenderSystem* renderer, float window_width);
    bool is_boss_alive() const;
    int get_player_score() const;
    bool is_boss_fight;
    bool boss_spawned_this_cycle;
    int  next_boss_threshold;
    Entity current_boss;

    // Spawn timers
    float next_cruiser_spawn;
    float next_fish_spawn;
    float next_shield_spawn;
    float next_freeze_spawn;
    float next_gunpoint_spawn;
    float next_helgedog_spawn;
    float powerup_global_cooldown;
    float next_blackhole_spawn_ms = 0.f;


    // which boss?
    int boss_round;

    AudioSystem* audio_system;
    std::default_random_engine* rng;
    std::uniform_real_distribution<float> uniform_dist;
};
