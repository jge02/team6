#pragma once

#include "common.hpp"

enum class ShellType {
    AP,	// Armor Piercing
    HE,	// High Explosive
    Bullet	// Rapid Bullet
};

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
    const ShellType PLAYER_DEFAULT_SHELL_TYPE = ShellType::AP;

    // ========== Enemy Config ==========
    const size_t MAX_NUM_DEADLYS = 100; // on screen

	// --- Helgedog Config ---
    const int HELGEDOG_MAX_HEALTH = 1;
    const int HELGEDOG_IMPACT_DAMAGE = 1;
    const int MAX_NUM_HELGEDOGS = 3;
	const int HELGEDOG_MOVE_SPEED = 280.f;

	// --- Cruiser Config ---
    const int CRUISER_MAX_HEALTH = 5;
    const int CURUISER_IMPACT_DAMAGE = 1;
    const float CRUISER_SPAWN_DELAY_MS = 3000.f;
    const float CRUISER_MOVE_SPEED = 250.f;
    const vec2 CRUISER_GUNPOINT_OFFSET = { -45.f, 0.f };
    const float CRUISER_FIRING_COOLDOWN_MS = 1000.f;

	// Common Enemy Shooting Config
    const float ENEMY_SHOOT_SPREAD_DEG = 30.0f;
    const ShellType ENEMY_DEFAULT_SHELL_TYPE = ShellType::AP;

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

    // ========== Shell Config ==========
    const vec2 SHELL_SIZE = vec2({ 10.f, 10.f });
    const float RICOCHET_PENETRATION_FACTOR = 0.9f; // Penetration deduction ratio after a ricochet
    const float RICOCHET_ANGLE_THRESHOLD_DEG = 30.f; // minimum incident angle to ricochet
    
    // Armor-Piercing (AP) Shell
    const float AP_PENETRATION = 3.0f;
    const float AP_DAMAGE_BASE = 2.0f;
    const float AP_DAMAGE_BONUS_RANGE = 0.25f;
    const float AP_SHELL_SPEED = 600.f;
    const float AP_FIRING_COOLDOWN_MS = 300.f;
    const vec3 AP_SHELL_COLOR = vec3({ 0.7f, 0.85f, 1.0f }); // Light blue
    
    // High-Explosive (HE) Shell
    const float HE_PENETRATION = 1.0f;
    const float HE_DAMAGE_BASE = 4.0f;
    const float HE_DAMAGE_BONUS_RANGE = 0.30f;
    const float HE_SHELL_SPEED = 450.f;
    const float HE_FIRING_COOLDOWN_MS = 400.f;
    const float HE_NON_PENETRATION_DAMAGE_RATIO = 0.33f;
    const vec3 HE_SHELL_COLOR = vec3({ 1.0f, 0.65f, 0.0f }); // Orange
    
    // Bullet (Rapid Fire)
    const float BULLET_PENETRATION = 1.5f;
    const float BULLET_DAMAGE_BASE = 1.0f;
    const float BULLET_DAMAGE_BONUS_RANGE = 0.15f;
    const float BULLET_SHELL_SPEED = 800.f;
    const float BULLET_FIRING_COOLDOWN_MS = 100.f;
    const vec3 BULLET_SHELL_COLOR = vec3({ 1.0f, 1.0f, 0.0f }); // Yellow

    // ========== Armor Config ==========
    const float PLAYER_ARMOR_THICKNESS = 1.0f;
    const float CRUISER_ARMOR_THICKNESS = 2.0f;

    // ========== Visual Effects Config ==========
    const float LIGHTUP_DURATION_MS = 1000.f;

	// ========== FPS Config ==========
	const float FPS_UPDATE_INTERVAL_MS = 1000.f; // Update FPS display every second
	// ========== AI Config ==========
	const float AI_DECISION_PERIOD_MS = 500.f;  // how often to re-evaluate the best action
	const float HYSTERESIS_BOUNS = 0.15f;        // extra score if same intent as last frame
	const float NOISE_AMP = 0.05f;              // small randomness for variety

    // ========== Label Config ==========
	const vec2 FPS_LABEL_POS = vec2({ 120.0f, 50.0f }); // Top-left corner
	const vec3 FPS_LABEL_COLOR = vec3({ 1.0f, 1.0f, 1.0f }); // White color
	const float FPS_LABEL_SIZE = 1.0f;

	const vec2 SHELL_TYPE_LABEL_POS = vec2({ 1190.0f, 800.0f }); // Bottom-right corner
	const vec3 SHELL_TYPE_LABEL_COLOR = vec3({ 1.0f, 1.0f, 1.0f }); // White color
    const float SHELL_TYPE_LABEL_SIZE = 1.0f;

	const vec2 POINTS_LABEL_POS = vec2({ 1190.0f, 50.0f }); // Top-right corner
    const vec3 POINTS_LABEL_COLOR = vec3({ 1.0f, 1.0f, 1.0f }); // White color
	const float POINTS_LABEL_SIZE = 1.0f;

	const vec2 ENEMY_HP_LABEL_OFFSET = vec2({ -100.f, -100.f }); // Offset from enemy position
	const vec3 ENEMY_HP_LABEL_COLOR = vec3({ 1.0f, 1.0f, 1.0f }); // White color
	const float ENEMY_HP_LABEL_SIZE = 1.0f;

	const float ENEMY_HP_LABEL_UPDATE_INTERVAL_MS = 33.3f; // Update Enemies' labels every 33.3ms

}
