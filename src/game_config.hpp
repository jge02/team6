#pragma once

#include "common.hpp"
#include <string>

enum class ShellType {
    AP,	// Armor Piercing
    HE,	// High Explosive
    Bullet	// Rapid Bullet
};

namespace GameConfig {
    // ========== Window Config ==========
    const int WINDOW_WIDTH_PX = 1440;
    const int WINDOW_HEIGHT_PX = 850;
    
    // ========== Render Layer Config ==========
    const int LAYER_BACKGROUND = -100;
    const int LAYER_GAME_ENTITIES = 0;
    const int LAYER_BOSS_MODULES = 1;
    const int LAYER_BOSS_BODY = 2;
    const int LAYER_EFFECTS = 50;
    const int LAYER_HUD = 100;
    const int LAYER_ENEMY_HP_LABELS = 90;
    
    //========== AUDIO Config ==========
	const int BACKGROUND_MUSIC_VOLUME = 50; // 0 - 128
	const int EFFECTS_VOLUME = 60; // 0 - 128
    const int MAX_AUDIO_CHANNELS = 64;
    // ========== Player Config ==========
    const int PLAYER_MAX_HEALTH = 3;
    const int PLAYER_DEATH_TIMER_MS = 3000;
    const float PLAYER_MOVE_SPEED = 400.f;
    const float PLAYER_DRAG_COEF_BASIC = 10000.f;
    const float PLAYER_HIT_INVINCIBLE_TIME_MS = 1000.f;
    const float PLAYER_DRAG_COEF_ADVANCED = 0.5f;
    const vec2 PLAYER_GUNPOINT_OFFSET = { 75.f, 0.f };
    const vec3 PLAYER_ALIVE_COLOR = { 1.f, 0.8f, 0.8f };
    const vec3 PLAYER_DEATH_COLOR = { 1.f, 0.2f, 0.2f };
    const float PLAYER_DEATH_SINK_SPEED = 100.f;
    const float PLAYER_1_WIDTH = 150.f;  
    const float PLAYER_1_HEIGHT = 100.f;

    // ========== Player Shooting Config ==========
    const float PLAYER_SHOOT_SPREAD_DEG = 5.0f;
    const ShellType PLAYER_DEFAULT_SHELL_TYPE = ShellType::AP;

    // ========== Enemy Config ==========
    const size_t MAX_NUM_DEADLYS = 100; // on screen

    // ========== Boss Config ==========
    const int  BOSS_TRIGGER_SCORE = 20;  
    const int BOSS_SCORE = 40;
    const int BOSS_MODULE_SCORE = 5;

    const float BOSS_1_WIDTH = 340.f;
    const float BOSS_1_HEIGHT = 220.f;

    const float BOSS_Y_POSITION = 150.f;
    const float BOSS_SPEED_X = 80.f;
    const float BOSS_SPEED_Y = 0.f;
    const float BOSS_BOUND_MARGIN = 20.f;
    const int   BOSS_MAX_HP = 160;
    const float BOSS_ARMOR = 2.f;

    const float DMG_TO_BOSS_WHEN_HIT_BOSS = 1.00f; 
    const float DMG_TO_MODULE_WHEN_HIT_BOSS = 0.00f; 
    const float DMG_TO_MODULE_WHEN_HIT_MODULE = 1.00f; 
    const float DMG_TO_BOSS_WHEN_HIT_MODULE = 0.5f; 

    const float BOSS_TURRET_COOLDOWN_MS = 400.f;
    const vec2  BOSS_TURRET_GUNPOINT = { 30.f, 0.f };

    // --- Boss Module Config ---
    const int   BOSS_MODULE_COUNT = 4;
    const int   BOSS_MODULE_MAX_HP = 10;
    const float BOSS_MODULE_ARMOR = 1.f;
    const vec2  BOSS_MODULE_OFFSETS[BOSS_MODULE_COUNT] = {
        { -120.f,  75.f }, { 120.f,  75.f },
        { -160.f, -9.7 }, { 160.f, -9.7}
    };

	// --- Helldog Config ---
    const int HELLDOG_MAX_HEALTH = 1;
    const int HELLDOG_IMPACT_DAMAGE = 1;
    const float HELLDOG_SPAWN_DELAY_MS = 2000.f;
	const float HELLDOG_MOVE_SPEED = 280.f;
    const int HELLDOG_SCORE = 1;

	// --- Cruiser Config ---
    const int CRUISER_MAX_HEALTH = 10;
    const int CRUISER_IMPACT_DAMAGE = 1;
    const float CRUISER_SPAWN_DELAY_MS = 4000.f;
    const float CRUISER_MOVE_SPEED = 225.f;
    const float CRUISER_1_MOVE_SPEED = 200.f;
    const vec2 CRUISER_GUNPOINT_OFFSET = { -70.f, 0.f };
    const vec2 CRUISER_1_GUNPOINT_OFFSET = { -70.f, 0.f };
    const float CRUISER_FIRING_COOLDOWN_MS = 1000.f;
    const int CRUISER_SCORE = 4;

	// Common Enemy Shooting Config
    const float ENEMY_SHOOT_SPREAD_DEG = 30.0f;
    const ShellType ENEMY_DEFAULT_SHELL_TYPE = ShellType::AP;

    // ========== Fish Config ==========
    const size_t MAX_NUM_FISH = 5;
    const float FISH_SPAWN_DELAY_MS = 7500.f;
    const float FISH_MOVE_SPEED = 200.f;
    const int FISH_HEAL_AMOUNT = 1;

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
    const float RICOCHET_ANGLE_THRESHOLD_DEG = 45.f; // minimum incident angle to ricochet
    
    // Armor-Piercing (AP) Shell
    const float AP_PENETRATION = 5.0f;
    const float AP_DAMAGE_BASE = 2.0f;
    const float AP_DAMAGE_BONUS_RANGE = 0.25f;
    const float AP_SHELL_SPEED = 600.f;
    const float AP_FIRING_COOLDOWN_MS = 250.f;
    const vec3 AP_SHELL_COLOR = vec3({ 0.7f, 0.85f, 1.0f }); // Light blue
    
    // High-Explosive (HE) Shell
    const float HE_PENETRATION = 2.5f;
    const float HE_DAMAGE_BASE = 4.0f;
    const float HE_DAMAGE_BONUS_RANGE = 0.33f;
    const float HE_SHELL_SPEED = 450.f;
    const float HE_FIRING_COOLDOWN_MS = 400.f;
    const float HE_NON_PENETRATION_DAMAGE_RATIO = 0.33f;
    const vec3 HE_SHELL_COLOR = vec3({ 1.0f, 0.65f, 0.0f }); // Orange
    
    // Bullet (Rapid Fire)
    const float BULLET_PENETRATION = 2.5f;
    const float BULLET_DAMAGE_BASE = 1.0f;
    const float BULLET_DAMAGE_BONUS_RANGE = 0.15f;
    const float BULLET_SHELL_SPEED = 1000.f;
    const float BULLET_FIRING_COOLDOWN_MS = 100.f;
    const vec3 BULLET_SHELL_COLOR = vec3({ 1.0f, 1.0f, 0.0f }); // Yellow
    
    // Enemy Shell Color
    const vec3 ENEMY_SHELL_COLOR = vec3({ 1.0f, 0.85f, 0.7f });

    // ========== Armor Config ==========
    const float PLAYER_ARMOR_THICKNESS = 1.0f;
    const float CRUISER_ARMOR_THICKNESS = 2.0f;

    // ========== Visual Effects Config ==========
    const float LIGHTUP_DURATION_MS = 1000.f;

	// ========== FPS Config ==========
	const float FPS_UPDATE_INTERVAL_MS = 1000.f; // Update FPS display every second

    // ========== Label Config ==========
	const std::string DUMB_FPS_LABEL_PREFIX = "FPS: ";

	const vec2 DUMB_FPS_LABEL_POS = vec2({ 120.0f, 50.0f }); // Top-left corner
	const vec3 DUMB_FPS_LABEL_COLOR = vec3({ 1.0f, 1.0f, 1.0f }); // White color
	const float DUMB_FPS_LABEL_SIZE = 1.4f;

	const vec2 SMART_FPS_LABEL_OFFSET = vec2({ 120.0f, 5.0f }); // Offset from top-left corner
	const vec3 SMART_FPS_LABEL_COLOR = vec3({ 1.0f, 1.0f, 0.0f }); // Yellow color
	const float SMART_FPS_LABEL_SIZE = 2.0f;

    const std::string DUMB_SHELL_TYPE_DISPLAY = "Shell Type: "; 

	const vec2 DUMB_SHELL_TYPE_LABEL_POS = vec2({ 960.0f, 750.0f }); // Bottom-right corner
	const vec3 DUMB_SHELL_TYPE_LABEL_COLOR = vec3({ 1.0f, 1.0f, 1.0f }); // White color
    const float DUMB_SHELL_TYPE_LABEL_SIZE = 1.0f;

    const vec2 SMART_SHELL_TYPE_LABEL_OFFSET_AP = vec2({ 250.0f, -45.0f });
    const vec2 SMART_SHELL_TYPE_LABEL_OFFSET_HE = vec2({ 250.0f, 5.0f });
    const vec2 SMART_SHELL_TYPE_LABEL_OFFSET_BULLET = vec2({ 250.0f, 55.0f });

    const vec3 SMART_SHELL_TYPE_LABEL_COLOR_OTHER = vec3({ 1.0f, 1.0f, 1.0f }); // White color
    const vec3 SMART_SHELL_TYPE_LABEL_COLOR_CURRENT = vec3({ 1.0f, 1.0f, 0.0f }); // Yellow color
    const float SMART_SHELL_TYPE_LABEL_SIZE_OTHER = 1.4f;
    const float SMART_SHELL_TYPE_LABEL_SIZE_CURRENT = 2.0f;

	const std::string DUMB_POINTS_LABEL_PREFIX = "Points: ";

	const vec2 DUMB_POINTS_LABEL_POS = vec2({ 1180.0f, 50.0f }); // Top-right corner
    const vec3 DUMB_POINTS_LABEL_COLOR = vec3({ 1.0f, 1.0f, 1.0f }); // White color
	const float DUMB_POINTS_LABEL_SIZE = 1.4f;

	const vec2 SMART_POINTS_LABEL_OFFSET = vec2({ 190.0f, 5.0f }); // Offset from top-right corner
	const vec3 SMART_POINTS_LABEL_COLOR = vec3({ 1.0f, 1.0f, 0.0f }); // Yellow color
	const float SMART_POINTS_LABEL_SIZE = 2.0f;

	const vec2 ENEMY_HP_LABEL_OFFSET = vec2({ -100.f, -100.f }); // Offset from enemy position
	const vec3 ENEMY_HP_LABEL_COLOR = vec3({ 1.0f, 1.0f, 1.0f }); // White color
	const float ENEMY_HP_LABEL_SIZE = 0.9f;
    
	const std::string DUMB_PLAYER_HP_LABEL_PREFIX = "HP: ";

	const vec2 DUMB_PLAYER_HP_LABEL_POS = vec2({ 100.0f, 820.0f }); // Bottom-left corner
	const vec3 DUMB_PLAYER_HP_LABEL_COLOR = vec3({ 1.0f, 1.0f, 1.0f }); // White color
	const float DUMB_PLAYER_HP_LABEL_SIZE = 1.4f;

	const vec2 SMART_PLAYER_HP_LABEL_OFFSET = vec2({ 200.0f, 5.0f }); // Offset from bottom-left corner
	const vec3 SMART_PLAYER_HP_LABEL_COLOR_NORMAL = vec3({ 1.0f, 1.0f, 0.0f }); // Yellow color
    const vec3 SMART_PLAYER_HP_LABEL_COLOR_LOW_HP = vec3({ 0.9f, 0.1f, 0.0f }); // Red color when player's HP is low 
	const float SMART_PLAYER_HP_LABEL_SIZE = 2.0f;

    // TODO: Change the threshold to 0.1 in M4, after the attribute inflation is implemented
    const float SMART_PLAYER_HP_LOW_HP_PROP_THRESHOLD = 0.34f; // Threshold to consider low HP

	const float ENEMY_HP_LABEL_UPDATE_INTERVAL_MS = 33.3f; // Update Enemies' labels every 33.3ms

    // === Shell HUD Icons config ===
    static const vec2 SHELL_ICON_BASE_POS = { WINDOW_WIDTH_PX - 350.f, WINDOW_HEIGHT_PX - 80.f }; 
    static const vec2 SHELL_ICON_SIZE_CURRENT = { 112.5f, 112.5f };
    static const vec2 SHELL_ICON_SIZE_OTHER = { 75.f, 75.f };

    static const vec2 SHELL_ICON_OFFSET_AP = { 0.f, 0.f };
    static const vec2 SHELL_ICON_OFFSET_HE = { 112.5f, 0.f };
    static const vec2 SHELL_ICON_OFFSET_BULLET = { 225.f, 0.f };
    
    static const float SHELL_ICON_OPACITY = 0.5f;
 
// ========== AI Config ==========
    namespace AI {
        const float AI_DECISION_PERIOD_MS = 500.f;
        const float HYSTERESIS_BOUNS = 0.15f;
        const float NOISE_AMP = 0.05f;
        const float THREAT_SENSITIVITY = 1.2f;
        const float THREAT_SIGMOID_CENTER = 0.5f;
        const float THREAT_SIGMOID_SHARPNESS = 10.f;
        const float RETREAT_HP_WEIGHT = 0.5f;
        const float RETREAT_THREAT_WEIGHT = 0.5f;

        // Helldog
        const float HELLDOG_AGGRESSION = 2.0f;
        const float HELLDOG_FEAR = 0.05f;
        const float HELLDOG_SURVIVAL = 0.05f;
        const float HELLDOG_DECIDE_INTERVAL_MS = 120.f;
        const float HELLDOG_SMOOTH_ALPHA = 0.8f;

        // Cruiser
        const float CRUISER_AGGRESSION = 0.2f;
        const float CRUISER_FEAR = 0.3f;
        const float CRUISER_SURVIVAL = 1.2f;
        const float CRUISER_DECIDE_INTERVAL_MS = 200.f;
        const float CRUISER_SMOOTH_ALPHA = 0.6f;

        // Warship Carrier
        const float WARSHIP_AGGRESSION = 0.3f;
        const float WARSHIP_FEAR = 1.0f;
        const float WARSHIP_SURVIVAL = 1.0f;
        const float WARSHIP_DECIDE_INTERVAL_MS = 300.f;
        const float WARSHIP_SMOOTH_ALPHA = 0.4f;
    }

    // ========== Collision Physics Config ==========
    const float SPATIAL_HASH_CELL_SIZE = 100.0f;
    const float DFLT_BOUNCINESS_COEF = 0.1f;      // [0, 1]: 0 = inelastic, 1 = elastic
    const float DFLT_FRICTION_COEF = 5.0f;
    const float DFLT_MASS = 1.0f;
    const float SHELL_MASS = 0.1f;
    const float PLAYER_MASS = 2.0f;
    const float ENEMY_MASS = 5.0f;
    const float BOSS_BODY_MASS = 50.f;
    const float BOSS_MODULE_MASS = 50.f;
    
    // Continuous Collision Detection params
    const int MAX_CCD_ITERATIONS = 5;             // Newton's method iterations
    const float CCD_EPSILON = 0.001f;             // Convergence threshold

    // ========== Tutorial Config ==========
    namespace Tutorial {
        // Player starting position in tutorial
        const vec2 PLAYER_START_POS = { 200.f, 425.f };
        const vec2 PLAYER_GUNPOINT_POS = { 75.f, 0.f };

        // Step completion conditions
        const float MOVEMENT_COMPLETION_DISTANCE = 50.f;
        const float MOVEMENT_COMPLETION_DISTANCE_SQ = MOVEMENT_COMPLETION_DISTANCE * MOVEMENT_COMPLETION_DISTANCE;
        const int SHOOTING_TARGETS_REQUIRED = 3;
        const int COMBAT_ENEMIES_REQUIRED = 1;

        // Entity position
        const float TARGET_SPAWN_X = 1040.f;
        const float TARGET_SPAWN_Y_START = 200.f;
        const float TARGET_SPAWN_Y_SPACING = 200.f;
        const float ENEMY_SPAWN_X = 1040.f;
        const float MOVEMENT_TARGET_X = 1140.f;

        // Entity properties
        const float TARGET_HEALTH = 5.f;
        const vec2 TARGET_SCALE = { 50.f, 50.f };
        const vec2 MARKER_SCALE = { 80.f, 80.f };

        // UI Layout
        const vec2 INSTRUCTION_TEXT_POS = { 720.f, 50.f };
        const float INSTRUCTION_TEXT_SCALE = 1.0f;
        const vec3 INSTRUCTION_TEXT_COLOR = { 1.0f, 1.0f, 1.0f };

        const vec2 PROGRESS_TEXT_POS = { 720.f, 100.f };
        const float PROGRESS_TEXT_SCALE = 0.8f;
        const vec3 PROGRESS_TEXT_COLOR = { 1.0f, 1.0f, 0.0f };

        // Step text strings
        const char* const MOVEMENT_INSTRUCTION = "Step 1: Use WASD to move to the target marker";
        const char* const SHOOTING_INSTRUCTION = "Step 2: Left-click to shoot and destroy 3 targets";
        const char* const COMBAT_INSTRUCTION = "Step 3: Destroy the enemy cruiser!";
        const char* const COMPLETED_INSTRUCTION = "Tutorial Complete! Press ESC to return to menu";

        const char* const MOVEMENT_PROGRESS = "Tutorial Step 1/3 - Movement";
        const char* const SHOOTING_PROGRESS_PREFIX = "Tutorial Step 2/3 - Shooting (Targets: ";
        const char* const COMBAT_PROGRESS = "Tutorial Step 3/3 - Combat";
        const char* const COMPLETED_PROGRESS = "Tutorial Complete!";
    }

}
