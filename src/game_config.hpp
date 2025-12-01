#pragma once

#include "common.hpp"
#include <string>
#include <array>
#include <cmath>

enum class ShellType {
    AP,	// Armor Piercing
    HE,	// High Explosive
    Bullet	// Rapid Bullet
};

namespace GameConfig {
    // ========== Window Config ==========
    constexpr int WINDOW_WIDTH_PX = 1920;
    constexpr int WINDOW_HEIGHT_PX = 1080;
    constexpr const char* WINDOW_TITLE = "Space Defender";
    
    // ========== Render Layer Config ==========
    const int LAYER_BACKGROUND = -100;
    const int LAYER_POWERUP = 5;
    const int LAYER_SHELLS = 10;
    const int LAYER_ENEMIES = 15;
    const int LAYER_GAME_ENTITIES = 15;
    const int LAYER_BOSS_TURRET_REAR = 18;
    const int LAYER_BOSS_MAIN_GUN = 19;
    const int LAYER_BOSS_SPAWNER = 19;
    const int LAYER_BOSS_BODY = 20;
    const int LAYER_BOSS_TURRET_FRONT = 22;
    const int LAYER_BOSS_MODULES = 22;  
    const int LAYER_BLACKHOLE = LAYER_BACKGROUND + 1;
    const int LAYER_PLAYER = 30;              
    const int LAYER_SHIELD = 32;              
    const int LAYER_EFFECTS = 50;             
    const int LAYER_ENEMY_HP_LABELS = 90;     
    const int LAYER_HUD = 100;
    
    //========== AUDIO Config ==========
	const int BACKGROUND_MUSIC_VOLUME = 50; // 0 - 128
	const int EFFECTS_VOLUME = 60; // 0 - 128
    const int MAX_AUDIO_CHANNELS = 128;
    // ========== Player Config ==========
    const int PLAYER_MAX_HEALTH = 5;
    const int PLAYER_DEATH_TIMER_MS = 3000;
    const float PLAYER_MOVE_SPEED = 400.f;
    const float PLAYER_DRIFT_ACCELERATION = 1200.f;
    const float PLAYER_DRAG_COEF_BASIC = 10000.f;
    const float PLAYER_HIT_INVINCIBLE_TIME_MS = 1000.f;
    const float PLAYER_DRAG_COEF_ADVANCED = 1.0f;
    const float PLAYER_BLACK_HOLE_ESCAPE_SPEED = 400.f;
    const vec2 PLAYER_GUNPOINT_OFFSET = { 75.f, 0.f };
	const std::array<vec2, 2> PLAYER_EXTRA_GUNPOINT_OFFSETS = {
	    vec2({ -10.f, -30.f }),
	    vec2({ -10.f, 30.f })
	};
	const int PLAYER_GUNPOINTS_PER_POWERUP = 2;
	const float GUNPOINT_POWERUP_DURATION_MS = 5000.f;
	const float POWERUP_STAGGER_EXTRA_MS = 2000.f;
	const float POWERUP_GLOBAL_COOLDOWN_MS = 1500.f;
	const float POWERUP_SPEED_SCALING = 0.2f; // portion of global speed increase applied to power-up timers
	const float GUNPOINT_FLICKER_WARNING_MS = 2500.f;
	const float GUNPOINT_FLICKER_MAX_PERIOD_MS = 600.f;
	const float GUNPOINT_FLICKER_MIN_PERIOD_MS = 80.f;
	const float GUNPOINT_FLICKER_MIN_ALPHA = 0.05f;
    const vec3 PLAYER_ALIVE_COLOR = { 1.f, 0.8f, 0.8f };
    const vec3 PLAYER_DEATH_COLOR = { 1.f, 0.2f, 0.2f };
    const float PLAYER_DEATH_SINK_SPEED = 100.f;
    const float PLAYER_1_WIDTH = 150.f;  
    const float PLAYER_1_HEIGHT = 100.f;
    const float PLAYER_SHIELD_CAPACITY = 6.f; 
    const float PLAYER_SHIELD_SCALE_FACTOR = 1.2f;
    // ========== Particle Config ==========
    const size_t PARTICLE_SYSTEM_MAX_BATCH = 512;
    const float DRIFT_PARTICLE_RATE = 220.f;
    const float DRIFT_PARTICLE_MIN_LIFE_MS = 150.f;
    const float DRIFT_PARTICLE_MAX_LIFE_MS = 420.f;
    const float DRIFT_PARTICLE_MIN_SPEED = 180.f;
    const float DRIFT_PARTICLE_MAX_SPEED = 520.f;
    const float DRIFT_PARTICLE_START_SIZE = 26.f;
    const float DRIFT_PARTICLE_END_SIZE = 4.f;
    const vec3 DRIFT_PARTICLE_COLOR_START = { 1.0f, 0.85f, 0.45f };
    const vec3 DRIFT_PARTICLE_COLOR_END = { 0.2f, 0.4f, 1.2f };
    const float DRIFT_PARTICLE_START_ALPHA = 0.95f;
    const float DRIFT_PARTICLE_END_ALPHA = 0.0f;

    const float BLACK_HOLE_PARTICLE_RATE = 360.f;
    const float BLACK_HOLE_PARTICLE_MIN_LIFE_MS = 600.f;
    const float BLACK_HOLE_PARTICLE_MAX_LIFE_MS = 1400.f;
    const float BLACK_HOLE_PARTICLE_MIN_SPEED = 80.f;
    const float BLACK_HOLE_PARTICLE_MAX_SPEED = 220.f;
    const float BLACK_HOLE_PARTICLE_START_SIZE = 18.f;
    const float BLACK_HOLE_PARTICLE_END_SIZE = 2.f;
    const vec3 BLACK_HOLE_PARTICLE_COLOR_START = { 1.1f, 0.4f, 0.25f };
    const vec3 BLACK_HOLE_PARTICLE_COLOR_END = { 0.5f, 0.05f, 0.05f };
    const float BLACK_HOLE_PARTICLE_START_ALPHA = 0.65f;
    const float BLACK_HOLE_PARTICLE_END_ALPHA = 0.0f;
    const float BLACK_HOLE_PARTICLE_PULL = 900.f;
    const float BLACK_HOLE_PARTICLE_SWIRL = 8.5f;
    const float BLACK_HOLE_DURATION_MS = 8000.f;
    const float BLACK_HOLE_RADIUS = 600.f;                  // Main pull size: bigger grabs things from farther away
    const float BLACK_HOLE_DRIFT_RADIUS = 600.f;
    const float BLACK_HOLE_DEFAULT_STRENGTH = 3e7f;
    const float BLACK_HOLE_MIN_DISTANCE = 80.f;
    const float BLACK_HOLE_MAX_ACCELERATION = 4200.f;
    const float BLACK_HOLE_DAMAGE_RADIUS_RATIO = 0.15f;     // Portion of the pull zone that hurts on contact
    const float BLACK_HOLE_DAMAGE_RADIUS = BLACK_HOLE_RADIUS * BLACK_HOLE_DAMAGE_RADIUS_RATIO;
    const float BLACK_HOLE_PLAYER_FORCE_SCALE = 1.0f;
    const float BLACK_HOLE_ENEMY_FORCE_SCALE = 1.6f;
    const float BLACK_HOLE_SHELL_FORCE_SCALE = 0.1f;
    const float BLACK_HOLE_SHELL_TURN_RATE = 0.4f;
    const float BLACK_HOLE_SHELL_SPEED_CAP = 99999.f;
    const float BLACK_HOLE_SHELL_MIN_SPEED = 0.f;
    const float BLACK_HOLE_SHELL_SPIN_RATE = 0.f;
    const float BLACK_HOLE_SHELL_CURVE_FACTOR = 0.f;
    const float BLACK_HOLE_RADIAL_DAMPING = 3.0f;
    const float BLACK_HOLE_DAMAGE_INTERVAL_MS = 400.f;
    const float BLACK_HOLE_ROTATION_SPEED = 1.f; // radians per second
    const float BLACK_HOLE_COLLAPSE_DURATION_MS = 1200.f;
    const float BLACK_HOLE_ACTIVE_PULSE_SCALE = 0.25f;
    const float BLACK_HOLE_COLLAPSE_FORCE_MULT = 1.8f;
    const float BLACK_HOLE_COLLAPSE_SHELL_SPEED = 900.f;
    const float BLACK_HOLE_COLLAPSE_CLEANUP_RADIUS_FACTOR = 0.3f; // How big the final cleanup bubble is
    const float BLACK_HOLE_COLLAPSE_CLEANUP_MIN_RADIUS = 12.f;
    const float BLACK_HOLE_PARTICLE_SPAWN_RADIUS_RATIO = (260.f / 600.f); // Size of the swirling particle ring
    const float BLACK_HOLE_PARTICLE_BASE_SPAWN_RADIUS = BLACK_HOLE_RADIUS * BLACK_HOLE_PARTICLE_SPAWN_RADIUS_RATIO;

    const float SNIPER_FLASH_PARTICLE_RATE = 240.f;
    const float SNIPER_FLASH_PARTICLE_MIN_LIFE_MS = 90.f;
    const float SNIPER_FLASH_PARTICLE_MAX_LIFE_MS = 180.f;
    const float SNIPER_FLASH_PARTICLE_MIN_SPEED = 400.f;
    const float SNIPER_FLASH_PARTICLE_MAX_SPEED = 900.f;
    const float SNIPER_FLASH_PARTICLE_START_SIZE = 30.f;
    const float SNIPER_FLASH_PARTICLE_END_SIZE = 6.f;
    const vec3 SNIPER_FLASH_PARTICLE_COLOR_START = { 1.0f, 0.6f, 0.2f };
    const vec3 SNIPER_FLASH_PARTICLE_COLOR_END = { 0.2f, 0.6f, 1.0f };
    const float SNIPER_FLASH_PARTICLE_START_ALPHA = 0.95f;
    const float SNIPER_FLASH_PARTICLE_END_ALPHA = 0.0f;
    const float SNIPER_FLASH_PARTICLE_SPREAD_DEG = 25.f;
    const float SNIPER_FLASH_PARTICLE_SPAWN_RADIUS = 6.f;
    const float SNIPER_FLASH_PARTICLE_DRAG = 2.5f;
    const float SNIPER_TRAIL_PARTICLE_RATE = 300.f;
    const float SNIPER_TRAIL_PARTICLE_MIN_LIFE_MS = 200.f;
    const float SNIPER_TRAIL_PARTICLE_MAX_LIFE_MS = 400.f;
    const float SNIPER_TRAIL_PARTICLE_MIN_SPEED = 50.f;
    const float SNIPER_TRAIL_PARTICLE_MAX_SPEED = 150.f;
    const float SNIPER_TRAIL_PARTICLE_START_SIZE = 20.f;
    const float SNIPER_TRAIL_PARTICLE_END_SIZE = 6.f;
    const vec3 SNIPER_TRAIL_PARTICLE_COLOR_START = { 0.7f, 0.9f, 1.0f };
    const vec3 SNIPER_TRAIL_PARTICLE_COLOR_END = { 0.1f, 0.3f, 0.8f };
    const float SNIPER_TRAIL_PARTICLE_START_ALPHA = 0.8f;
    const float SNIPER_TRAIL_PARTICLE_END_ALPHA = 0.0f;
    const float SNIPER_TRAIL_PARTICLE_SPREAD_DEG = 12.f;
    const float SNIPER_TRAIL_PARTICLE_SPAWN_RADIUS = 4.f;
    const float SNIPER_TRAIL_PARTICLE_DRAG = 3.0f;

    const float ENEMY_TRAIL_PARTICLE_RATE = 260.f;
    const float ENEMY_TRAIL_PARTICLE_MIN_LIFE_MS = 160.f;
    const float ENEMY_TRAIL_PARTICLE_MAX_LIFE_MS = 360.f;
    const float ENEMY_TRAIL_PARTICLE_MIN_SPEED = 40.f;
    const float ENEMY_TRAIL_PARTICLE_MAX_SPEED = 120.f;
    const float ENEMY_TRAIL_PARTICLE_START_SIZE = 10.f;
    const float ENEMY_TRAIL_PARTICLE_END_SIZE = 4.f;
    const vec3 ENEMY_TRAIL_PARTICLE_COLOR_START = { 0.4f, 1.0f, 0.5f };
    const vec3 ENEMY_TRAIL_PARTICLE_COLOR_END = { 0.0f, 0.4f, 0.1f };
    const float ENEMY_TRAIL_PARTICLE_START_ALPHA = 0.65f;
    const float ENEMY_TRAIL_PARTICLE_END_ALPHA = 0.0f;
    const float ENEMY_TRAIL_PARTICLE_SPREAD_DEG = 10.f;
    const float ENEMY_TRAIL_PARTICLE_SPAWN_RADIUS = 3.f;
    const float ENEMY_TRAIL_PARTICLE_DRAG = 2.5f;

    const size_t ENEMY_DAMAGE_PARTICLE_MAX_COUNT = 30;
    const float ENEMY_DAMAGE_PARTICLE_RATE = 90.f;
    const float ENEMY_DAMAGE_PARTICLE_MIN_LIFE_MS = 140.f;
    const float ENEMY_DAMAGE_PARTICLE_MAX_LIFE_MS = 260.f;
    const float ENEMY_DAMAGE_PARTICLE_MIN_SPEED = 150.f;
    const float ENEMY_DAMAGE_PARTICLE_MAX_SPEED = 420.f;
    const float ENEMY_DAMAGE_PARTICLE_START_SIZE = 26.f;
    const float ENEMY_DAMAGE_PARTICLE_END_SIZE = 8.f;
    const vec3 ENEMY_DAMAGE_PARTICLE_COLOR_START = { 0.95f, 0.85f, 0.35f };
    const vec3 ENEMY_DAMAGE_PARTICLE_COLOR_END = { 0.8f, 0.6f, 0.2f };
    const float ENEMY_DAMAGE_PARTICLE_START_ALPHA = 0.95f;
    const float ENEMY_DAMAGE_PARTICLE_END_ALPHA = 0.0f;
    const float ENEMY_DAMAGE_PARTICLE_SPREAD_DEG = 42.f;
    const float ENEMY_DAMAGE_PARTICLE_SPAWN_RADIUS = 14.f;
    const float ENEMY_DAMAGE_PARTICLE_DRAG = 1.6f;
    const float ENEMY_DAMAGE_PARTICLE_BURST = 20.f;
    const float ENEMY_DAMAGE_PARTICLE_BIAS_DEG = 12.f;

    // ========== Player Shooting Config ==========
    const float PLAYER_SHOOT_SPREAD_DEG = 5.0f;
    const ShellType PLAYER_DEFAULT_SHELL_TYPE = ShellType::AP;

    // ========== Enemy Config ==========
    const size_t MAX_NUM_DEADLYS = 100; // on screen

    // ========== Boss 1 Config ==========
    const int  BOSS_TRIGGER_SCORE = 20;  
    const int BOSS_SCORE = 20;
    const int BOSS_MODULE_SCORE = 10;

    const float BOSS_1_WIDTH = 340.f;
    const float BOSS_1_HEIGHT = 220.f;

    const float BOSS_Y_POSITION = 150.f;
    const float BOSS_SPEED_X = 160.f;
    const float BOSS_SPEED_Y = 0.f;
    const float BOSS_BOUND_MARGIN = 20.f;
    const int   BOSS_MAX_HP = 150;
    const float BOSS_ARMOR = 2.33f;

    // Dmg Factors
    const float DMG_TO_BOSS_WHEN_HIT_BOSS = 1.00f; 
    const float DMG_TO_MODULE_WHEN_HIT_BOSS = 0.00f; 
    const float DMG_TO_MODULE_WHEN_HIT_MODULE = 1.00f; 
    const float DMG_TO_BOSS_WHEN_HIT_MODULE = 0.5f; 

    const float BOSS_1_TURRET_COOLDOWN_MS = 1500.f;
    const float BOSS_1_TURRET_SHELL_SPEED = 900.f;

    // --- Boss 1 Module Config ---
    const int   BOSS_MODULE_COUNT = 4;
    const int   BOSS_MODULE_MAX_HP = 15;
    const float BOSS_MODULE_ARMOR = 2.25f;
    const float BOSS_1_MODULE_WIDTH = 90.f;
    const float BOSS_1_MODULE_HEIGHT = 130.f;
    const vec2  BOSS_MODULE_OFFSETS[BOSS_MODULE_COUNT] = {
        { -120.f,  75.f }, { 120.f,  75.f },
        { -160.f, -9.7 }, { 160.f, -9.7}
    };


    // ========== Boss 2 Config ==========
    const float BOSS_2_WIDTH = 380.f;  
    const float BOSS_2_HEIGHT = 240.f;

    const int   BOSS_2_TURRET_COUNT = 2;   
    const int   BOSS_2_SPAWNER_COUNT = 1;  

    const vec2 BOSS_2_TURRET_OFFSETS[BOSS_2_TURRET_COUNT] = {
        { -170.f,  30.f },
        {  170.f,  30.f },
    };

    const vec2 BOSS_2_SPAWNER_OFFSET = { 0.f, 130 };

    const float BOSS_2_SPAWNER_COOLDOWN_MS = 5000.f; 
    const int   BOSS_2_SPAWNER_BURST_COUNT = 5;  
    const float BOSS_2_TURRET_COOLDOWN_MS = 2500.f;
    const float BOSS_2_TURRET_SHELL_SPEED = 600.f;


    const vec2  BOSS_TURRET_GUNPOINT = { 0, BOSS_1_MODULE_HEIGHT/2 };


    // ========== Boss 3 Config ==========
    const float BOSS_3_WIDTH = 380.f;
    const float BOSS_3_HEIGHT = 240.f;

    const int   BOSS_3_TURRET_COUNT = 4;

    const vec2  BOSS_3_MODULE_OFFSETS[BOSS_3_TURRET_COUNT] = {
       { -110.f,  75.f }, { 110.f,  75.f },
       { -173.f, -6.f }, { 173.f, -6.f}
    };

    const float BOSS_3_TURRET_COOLDOWN_MS = 3500.f;
    const float BOSS_3_TURRET_SHELL_SPEED = 600.f;

    const float BOSS_3_BLACK_HOLE_COOLDOWN_MS = 3000.f;  
    const float BOSS_3_BLACK_HOLE_COOLDOWN_JITTER = 0.3f; // +/-30% random variation
    const float BOSS_3_BLACK_HOLE_STRENGTH = BLACK_HOLE_DEFAULT_STRENGTH / 2.8f;   
    const int   BOSS_3_MAX_ACTIVE_BLACK_HOLES = 6;      
    const int   BOSS_3_BLACK_HOLES_PER_SPAWN = 3;
    const float BOSS_3_BLACK_HOLE_DURATION_MS = 6000.f;
    const float BOSS_3_BLACK_HOLE_RADIUS_SCALE = 0.6f;                                      // Boss 3 pull size compared to normal holes
    const float BOSS_3_BLACK_HOLE_RADIUS_OVERRIDE = BLACK_HOLE_RADIUS * BOSS_3_BLACK_HOLE_RADIUS_SCALE;
    const float BOSS_3_BLACK_HOLE_VISUAL_RADIUS_RATIO = 0.5f / BOSS_3_BLACK_HOLE_RADIUS_SCALE; // Boss 3 sprite size relative to pull size
    const float BOSS_3_BLACK_HOLE_VISUAL_RADIUS = BOSS_3_BLACK_HOLE_RADIUS_OVERRIDE * BOSS_3_BLACK_HOLE_VISUAL_RADIUS_RATIO;
    const float BOSS_3_BLACK_HOLE_DAMAGE_RADIUS_RATIO = (BLACK_HOLE_DAMAGE_RADIUS_RATIO * 0.7f) / BOSS_3_BLACK_HOLE_RADIUS_SCALE; // Boss 3 damage zone relative to pull size
    const float BOSS_3_BLACK_HOLE_DAMAGE_RADIUS = BOSS_3_BLACK_HOLE_RADIUS_OVERRIDE * BOSS_3_BLACK_HOLE_DAMAGE_RADIUS_RATIO;
    const float BOSS_3_BLACK_HOLE_MIN_DISTANCE = BOSS_3_BLACK_HOLE_RADIUS_OVERRIDE * 1.5f;
    const float BOSS_3_BLACK_HOLE_PARTICLE_SCALE = 0.4f;
    const float BOSS_3_BLACK_HOLE_SCALE_MIN = 0.8f;
    const float BOSS_3_BLACK_HOLE_SCALE_MAX = 1.3f;

	// --- Helldog Config ---
    const int HELLDOG_MAX_HEALTH = 2;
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
    const vec2 CRUISER_GUNPOINT_OFFSET = { -85.f, 0.f };
    const vec2 CRUISER_1_GUNPOINT_OFFSET = { -85.f, 0.f };
    const float CRUISER_FIRING_COOLDOWN_MS = 1000.f;
    const int CRUISER_SCORE = 4;

	// Common Enemy Shooting Config
    const float ENEMY_SHOOT_SPREAD_DEG = 30.0f;
    const ShellType ENEMY_DEFAULT_SHELL_TYPE = ShellType::AP;

    // ========== Health Power-UP Config ==========
    const size_t MAX_NUM_FISH = 5;
	const float FISH_SPAWN_DELAY_MS = 6000.f;
    const float FISH_MOVE_SPEED = 320.f;
    const int FISH_HEAL_AMOUNT = 2;
    const int FISH_INCREMENT_MAX_HP = 1;

    // ========== Shield Power-Up Config ==========
	const float SHIELD_SPAWN_DELAY_MS = 10000.f;
    const float SHIELD_MOVE_SPEED = 250.f;

    // ========== Freeze Power-Up Config ==========
    const float FREEZE_DURATION_MS = 4000.f;
    const float FREEZE_FLASH_DURATION_MS = 200.f;
	const float FREEZE_SPAWN_DELAY_MS = 15000.f;
    const float FREEZE_MOVE_SPEED = 200.f;

	// ========== Gunpoint Power-Up Config ==========
	const float GUNPOINT_SPAWN_DELAY_MS = 20000.f;
	const float GUNPOINT_MOVE_SPEED = 300.f;

    // ========== Spawning Config ==========
    const float OFFSCREEN_SPAWN_OFFSET = 150.f;
    const float SPAWN_DELAY_RANDOM_MIN = 0.75f;  // factor
    const float SPAWN_DELAY_RANDOM_MAX = 1.5f;  // factor

    // ========== Movement Config ==========
    const float SCREEN_BOUNDARY_MARGIN = 10.f;
    const float HIGHEST_CURVE_MOTION_RADIUS = 2000.f;
    const float LOWEST_CURVE_MOTION_RADIUS = HIGHEST_CURVE_MOTION_RADIUS / 2.0f;
    const float PROB_TURNS_RIGHT = 0.5f;    // probability of turning right
    const float LOWEST_ENEMY_VELOCITY_UNCERTAINTY = -0.01f;
    const float HIGHEST_ENEMY_VELOCITY_UNCERTAINTY = 0.01f;

    // ========== Shell Config ==========
    const vec2 SHELL_SIZE = vec2({ 15.f, 15.f });
    const float RICOCHET_PENETRATION_FACTOR = 0.9f; // Penetration deduction ratio after a ricochet
    const float RICOCHET_ANGLE_THRESHOLD_DEG = 45.f; // minimum incident angle to ricochet
    const float SHELL_CLEANUP_SPEED = 100.f; // Shells slower than this speed are removed
    
    // Armor-Piercing (AP) Shell
    const float AP_PENETRATION = 5.0f;
    const float AP_DAMAGE_BASE = 2.0f;
    const float AP_DAMAGE_BONUS_RANGE = 0.25f;
    const float AP_SHELL_SPEED = 800.f;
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

	// Spawning System Config
	const float BASE_SPAWN_SPEED = 0.75f;
	const float SLOPE_OF_SPAWN_SPEED_INCREASE = 0.01f; // Speed increase per 1 score
	const float MAX_SPAWN_SPEED = 2.5f;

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

	const vec2 DUMB_POINTS_LABEL_POS = vec2({ WINDOW_WIDTH_PX - 320.f, 50.0f }); // Top-right corner
    const vec3 DUMB_POINTS_LABEL_COLOR = vec3({ 1.0f, 1.0f, 1.0f }); // White color
	const float DUMB_POINTS_LABEL_SIZE = 1.4f;

	const vec2 SMART_POINTS_LABEL_OFFSET = vec2({ 190.0f, 5.0f }); // Offset from top-right corner
	const vec3 SMART_POINTS_LABEL_COLOR = vec3({ 1.0f, 1.0f, 0.0f }); // Yellow color
	const float SMART_POINTS_LABEL_SIZE = 2.0f;

    const float ENEMY_HP_LABEL_UPDATE_INTERVAL_MS = 33.3f;
	const vec2 ENEMY_HP_LABEL_OFFSET = vec2({ -8.f, -90.f }); // Offset from enemy position
	const vec3 ENEMY_HP_LABEL_COLOR = vec3({ 1.0f, 0.84f, 0.0f }); // gold color
	const float ENEMY_HP_LABEL_SIZE = 0.9f;
    
	const std::string DUMB_PLAYER_HP_LABEL_PREFIX = "HP: ";

	const vec2 DUMB_PLAYER_HP_LABEL_POS = vec2({ 100.0f, WINDOW_HEIGHT_PX - 60.0f }); // Bottom-left corner
	const vec3 DUMB_PLAYER_HP_LABEL_COLOR = vec3({ 1.0f, 1.0f, 1.0f }); // White color
	const float DUMB_PLAYER_HP_LABEL_SIZE = 1.4f;

	const vec2 SMART_PLAYER_HP_LABEL_OFFSET = vec2({ 200.0f, 5.0f }); // Offset from bottom-left corner
	const vec3 SMART_PLAYER_HP_LABEL_COLOR_NORMAL = vec3({ 1.0f, 1.0f, 0.0f }); // Yellow color
    const vec3 SMART_PLAYER_HP_LABEL_COLOR_LOW_HP = vec3({ 0.9f, 0.1f, 0.0f }); // Red color when player's HP is low 
	const float SMART_PLAYER_HP_LABEL_SIZE = 2.0f;
    // Low HP
    const float SMART_PLAYER_HP_LOW_HP_PROP_THRESHOLD = 0.4f; // Threshold to consider low HP
	const float SMART_PLAYER_HP_LOW_HP_ABSOLUTE_THRESHOLD = 1.0f; // Absolute threshold to consider low HP

    // ========== Reticle Config ==========
	const vec3 RETICLE_COLOR = vec3({ 0.0f, 1.0f, 0.0f }); // Green color
    const float RETICLE_HEIGHT = 15.0f;
	const float RETICLE_WIDTH = 7.5f;
	const float DISTANCE_FROM_CENTER = 5.0f; // Distance from the mouse position to the nearest vertex
    const float RETICLE_SPREAD_SHOT_INCREASE = 6.0f; // Additional distance applied per shot
    const float RETICLE_SPREAD_MAX_DISTANCE = 30.0f; // Clamp so the reticle cannot drift too far
    const float RETICLE_SPREAD_RECOVER_RATE = 55.0f; // Pixels per second returned towards the base distance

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
        constexpr float width_ratio(float ratio) { return WINDOW_WIDTH_PX * ratio; }
        constexpr float height_ratio(float ratio) { return WINDOW_HEIGHT_PX * ratio; }

        // Player starting position in tutorial
        const vec2 PLAYER_START_POS = { width_ratio(0.1f), height_ratio(0.4f) };
        const vec2 PLAYER_GUNPOINT_POS = { 75.f, 0.f };

        // Step completion conditions
        const float MOVEMENT_COMPLETION_DISTANCE = 50.f;
        const float MOVEMENT_COMPLETION_DISTANCE_SQ = MOVEMENT_COMPLETION_DISTANCE * MOVEMENT_COMPLETION_DISTANCE;
        const float DRIFT_HOLD_REQUIRED_MS = 5000.f;
    const int SHOOTING_TARGETS_REQUIRED = 3;
        
        // AP Tutorial conditions
        const int AP_CRUISERS_REQUIRED = 1;
    // Switch-ammo tutorial: number of shots required per shell type
    const int SWITCH_AMMO_REQUIRED_SHOTS = 10;
        
        // HE Tutorial conditions
        const int HE_PENETRATIONS_REQUIRED = 10;
        const int HE_SPLASHES_REQUIRED = 10;
        
        // Bullet Tutorial conditions
        const int BULLET_HELLDOGS_REQUIRED = 4;
        
        // Ricochet Tutorial conditions
        const int RICOCHET_REQUIRED = 20;
        
        // Penetration Tutorial conditions
        const int HEAVY_ARMOR_KILLS_REQUIRED = 1;
        const float HEAVY_ARMOR_THICKNESS = 3.0f;

        // Sniper Tutorial conditions
        const int SNIPER_KILLS_REQUIRED = 1;
        const float SNIPER_TARGET_HEALTH = 40.f;

        // Entity position
        const float TARGET_SPAWN_X = width_ratio(0.7f);
        const float TARGET_SPAWN_Y_START = height_ratio(0.2f);
        const float TARGET_SPAWN_Y_SPACING = height_ratio(0.25f);
        const float ENEMY_SPAWN_X = width_ratio(0.7f);
        const float MOVEMENT_TARGET_X = width_ratio(0.8f);
        
        // AP Tutorial enemy positions
        const float AP_CRUISER_SPAWN_X = width_ratio(0.7f);
        const float AP_CRUISER_Y_1 = height_ratio(0.3f);
        const float AP_CRUISER_Y_2 = height_ratio(0.5f);
        
        // HE Tutorial target positions
        const float HE_TARGET_SPAWN_X = width_ratio(0.7f);
        const float HE_TARGET_Y_START = height_ratio(0.2f);
        const float HE_TARGET_Y_SPACING = height_ratio(0.15f);
        
        // Bullet Tutorial helldog spawn positions
        const float BULLET_HELLDOG_SPAWN_X = width_ratio(0.8f);
        const float BULLET_HELLDOG_Y_START = height_ratio(0.2f);
        const float BULLET_HELLDOG_Y_SPACING = height_ratio(0.15f);

        // Entity properties
        const float TARGET_HEALTH = 5.f;
        const vec2 TARGET_SCALE = { 50.f, 50.f };
        const vec2 MARKER_SCALE = { 80.f, 80.f };

        // UI Layout
        const vec2 INSTRUCTION_TEXT_POS = { width_ratio(0.5f), height_ratio(0.1f) };
    // Instruction text scale (reduced to avoid overflow)
    const float INSTRUCTION_TEXT_SCALE = 0.9f;
        const vec3 INSTRUCTION_TEXT_COLOR = { 1.0f, 1.0f, 1.0f };

    const vec2 PROGRESS_TEXT_POS = { width_ratio(0.5f), height_ratio(0.2f) };
    const float PROGRESS_TEXT_SCALE = 0.8f;
        const vec3 PROGRESS_TEXT_COLOR = { 1.0f, 1.0f, 0.0f };
        
    // Description text position (place just below instruction text for visibility)
    const vec2 DESCRIPTION_TEXT_POS = { width_ratio(0.5f), height_ratio(0.16f) };
    // Slightly smaller scale to prevent long strings from clipping
    const float DESCRIPTION_TEXT_SCALE = 0.7f;
        const vec3 DESCRIPTION_TEXT_COLOR = { 0.8f, 0.8f, 1.0f };

    // Step text strings
    const char* const MOVEMENT_INSTRUCTION = "Move to the target marker.";
    const char* const DRIFT_INSTRUCTION = "Hold Space + WASD to drift continuously for 5 seconds.";
    const char* const SWITCH_AMMO_INSTRUCTION = "Fire 10 shots with each ammo type (AP, HE, Bullet).";
    const char* const COMPLETED_INSTRUCTION = "Tutorial Complete! Press ESC to return to menu.";
        
    // New tutorial instructions
    // Shorter instruction strings to avoid wrapping/off-screen
    const char* const AP_TUTORIAL_INSTRUCTION = "AP: Destroy 1 Cruiser";
    const char* const HE_TUTORIAL_INSTRUCTION = "HE: Cause penetration and splash";
    const char* const SNIPER_TUTORIAL_INSTRUCTION = "Sniper: Hold RMB with HE to eliminate";
    const char* const BULLET_TUTORIAL_INSTRUCTION = "Bullet: Destroy 4 Helldogs";
    const char* const RICOCHET_TUTORIAL_INSTRUCTION = "Ricochet: Trigger 20";
    const char* const PENETRATION_TUTORIAL_INSTRUCTION = "Penetration: Destroy Heavy Armored Cruiser";

    const char* const MOVEMENT_PROGRESS = "Use WASD to move.";
    const char* const DRIFT_PROGRESS_PREFIX = "Drift Tutorial";
    const char* const SWITCH_AMMO_PROGRESS_PREFIX = "Switch Ammo Progress";
    const char* const SNIPER_PROGRESS_PREFIX = "Sniper Tutorial";
    const char* const COMPLETED_PROGRESS = "Tutorial Complete!";

    // New tutorial descriptions
    const char* const SWITCH_AMMO_DESCRIPTION = "Switch ammo with mouse wheel or keys 1/2/3.";
    const char* const DRIFT_TUTORIAL_DESCRIPTION = "Hold Space together with any movement key (W/A/S/D) to drift for 5 seconds.";
    const char* const AP_TUTORIAL_DESCRIPTION = "AP: High penetration, medium damage, can ricochet, normal firing frequency, normal shell speed.";
    const char* const HE_TUTORIAL_DESCRIPTION = "HE: Low penetration, high damage if penetrated / low damage if not, cannot ricochet.";
    const char* const SNIPER_TUTORIAL_DESCRIPTION = "Hold right mouse with HE (2) for Sniper mode. Shots fly fast, hit hard, but cooldown is long.";
    const char* const BULLET_TUTORIAL_DESCRIPTION = "Bullet: Low penetration, low damage, can ricochet, super rapid firing, fast shell speed.";
    const char* const RICOCHET_TUTORIAL_DESCRIPTION = "Trigger Ricochet with AP shells. AP shell and Bullets Ricochet if the incident angle > 45 degrees.";
    const char* const PENETRATION_TUTORIAL_DESCRIPTION = "Use AP shells to penetrate heavy armor.";
    }

    // ========== Sniper Aiming Mode Config ==========
    namespace SniperMode {
        // Activation conditions
        const ShellType REQUIRED_SHELL_TYPE = ShellType::HE;
        
        // Shell stats when in sniper mode
        const float SPREAD_ANGLE_DEG = 0.0f;
        const float SHELL_SPEED = 7500.f;
        const float DAMAGE_BASE = 9.0f;
        const float FIRING_COOLDOWN_MS = 1000.f;
        const float PENETRATION = 999999.f;
        const vec2 SHELL_SIZE = vec2(20.f, 20.f);
        
        // Aiming line visual
        const vec3 AIMING_LINE_COLOR_FIRED = vec3(1.0f, 0.0f, 0.0f); // Red
        const vec3 AIMING_LINE_COLOR = vec3(0.7f, 0.9f, 1.0f); // Pale blue
        const float AIMING_LINE_ALPHA = 0.15f;
        const float AIMING_LINE_WIDTH = 1.5f;
        const float MAX_RAYCAST_DISTANCE = (float) std::sqrt(WINDOW_WIDTH_PX * WINDOW_WIDTH_PX + WINDOW_HEIGHT_PX * WINDOW_HEIGHT_PX);
        const float AIMING_LINE_FIRED_DURATION_MS = FIRING_COOLDOWN_MS;
        const float MUZZLE_FLASH_PARTICLE_BURST = 8.f;
        
        // Slow motion effect
        const float TIME_SCALE = 0.33f;
        const float TRANSITION_DURATION_MS = 250.f; // Color transition effect duration
        
        // Screen color tint for slow motion
        const vec3 COLOR_TINT_TARGET = vec3(0.7f, 0.85f, 1.0f);
        const vec3 COLOR_TINT_NORMAL = vec3(1.0f, 1.0f, 1.0f);
        
        // Audio effects
        const float AUDIO_VOLUME_SCALE = 0.66f;
    }

}
