#pragma once

#include "common.hpp"

namespace GameConfig {
    // ========== Window Config ==========
    const int WINDOW_WIDTH_PX = 1440;
    const int WINDOW_HEIGHT_PX = 850;

    // ========== Player Config ==========
    const int PLAYER_MAX_HEALTH = 1;
    const int PLAYER_DEATH_TIMER_MS = 3000;
    const float PLAYER_MOVE_SPEED = 400.f;
    const float PLAYER_DRAG_COEF_BASIC = 10000.f;
    const float PLAYER_DRAG_COEF_ADVANCED = 0.5f;
    const vec2 PLAYER_GUNPOINT_OFFSET = { 75.f, 0.f };
    const vec3 PLAYER_ALIVE_COLOR = { 1.f, 0.8f, 0.8f };
    const vec3 PLAYER_DEATH_COLOR = { 1.f, 0.2f, 0.2f };
    const float PLAYER_DEATH_SINK_SPEED = 100.f;
    const float PLAYER_1_WIDTH = 120.f;  
    const float PLAYER_1_HEIGHT = 90.f;

    // ========== Player Shooting Config ==========
    const float PLAYER_FIRING_COOLDOWN_MS = 300.f;
    const float PLAYER_SHOOT_SPREAD_DEG = 5.0f;

    // ========== Enemy Config ==========
    const size_t MAX_NUM_DEADLYS = 100; // on screen
    const int CRUISER_MAX_HEALTH = 1;
    const float CRUISER_SPAWN_DELAY_MS = 3000.f;
    const float CRUISER_MOVE_SPEED = 300.f;
    const vec2 CRUISER_GUNPOINT_OFFSET = { -45.f, 0.f };
    const float CRUISER_FIRING_COOLDOWN_MS = 1000.f;
    const float ENEMY_SHOOT_SPREAD_DEG = 30.0f;

    // ========== Fish Config ==========
    const size_t MAX_NUM_FISH = 5;
    const float FISH_SPAWN_DELAY_MS = 7500.f;
    const float FISH_MOVE_SPEED = 200.f;

    // ========== Spawning Config ==========
    const float OFFSCREEN_SPAWN_OFFSET = 150.f;

    // ========== Movement Config ==========
    const float SCREEN_BOUNDARY_MARGIN = 10.f;
    const float HIGHEST_CURVE_MOTION_RADIUS = 2000.f;
    const float LOWEST_CURVE_MOTION_RADIUS = HIGHEST_CURVE_MOTION_RADIUS / 2.0f;
    const float PROB_TURNS_RIGHT = 0.5f;    // probability of turning right
    const float LOWEST_ENEMY_VELOCITY_UNCERTAINTY = -0.01f;
    const float HIGHEST_ENEMY_VELOCITY_UNCERTAINTY = 0.01f;

    // ========== Bullet Config ==========
    const vec2 BULLET_SIZE = vec2({ 10.f, 10.f });
    const float BULLET_RICOCHET_ANGLE_DEG = 30.f; // minimum incident angle to ricochet
    const float BULLET_SPEED = 600.f;

    // ========== Visual Effects Config ==========
    const float LIGHTUP_DURATION_MS = 1000.f;

	// ========== FPS Config ==========
	const float FPS_UPDATE_INTERVAL_MS = 1000.f; // Update FPS display every second
	// ========== AI Config ==========
	const float AI_DECISION_PERIOD_MS = 500.f;  // how often to re-evaluate the best action
	const float HYSTERESIS_BOUNS = 0.2f;        // extra score if same intent as last frame
	const float NOISE_AMP = 0.05f;              // small randomness for variety

}
