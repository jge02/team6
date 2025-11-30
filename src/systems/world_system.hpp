#pragma once

// internal
#include "common.hpp"

// stlib
#include <vector>
#include <random>

#define SDL_MAIN_HANDLED
#include <SDL.h>
#include <SDL_mixer.h>

#include "render_system.hpp"

// Forward declarations
class DamageSystem;
class SpawningSystem;
class ShootingSystem;
class InputSystem;
class AudioSystem;
class MovementSystem;
class CleanupSystem;
class ScoreSystem;
class FlickerSystem;
class MenuSystem;
class AISystem;
class AnimationSystem;
class AttachSystem;
class TutorialSystem;
class HUDSystem;
class DamageSkinSystem;
class AttributeSystem;
class HealthBarSystem;
class ParticleSystem;
class BlackHoleSystem;

// Container for all our entities and game logic. Individual rendering / update is
// deferred to the relative update() methods
class WorldSystem
{
public:
	WorldSystem();

	// Creates a window
	GLFWwindow* create_window();

	// starts the game
	void init(RenderSystem* renderer);

	// Releases all associated resources
	~WorldSystem();

	// Steps the game ahead by ms milliseconds
	bool step(float elapsed_ms);

	// Check for collisions
	void handle_collisions();

	// Should the game be over ?
	bool is_over()const;

	// Request game exit (sets flag for main loop to exit)
	void request_quit();

	// Get the current time scale (for slow motion effect)
	float get_time_scale() const;

private:
	// Input callback functions
	void on_key(int key, int, int action, int mod);
	void on_mouse_move(vec2 pos);
	void on_mouse_button(int button, int action, int mods);
	void on_mouse_scroll(double xoffset, double yoffset);

	// restart level
	void restart_game();

	// Helpers for game state checks
	bool is_in_tutorial() const;
	bool is_in_game() const;

	// Tutorial-specific update logic
	void update_tutorial_step(float elapsed_ms);
	void handle_tutorial_collisions();
	void initialize_tutorial();
	void handle_tutorial_input(int key, int action, int mod);
	void update_tutorial_systems(float elapsed_ms);
	void exit_to_main_menu();
	void clear_gameplay_entities();
	void update_gunpoint_powerups(float elapsed_ms);

	// Sniper aiming mode
	void update_sniper_aiming_mode(float elapsed_ms);
	void enter_sniper_mode();
	void exit_sniper_mode();
	void exit_sniper_mode_for(Entity sniper_player);
	void update_sniper_raycast();
	void create_sniper_muzzle_emitters(Entity owner, SniperAimingMode& sniper);
	void destroy_sniper_muzzle_emitters(SniperAimingMode& sniper);
	void cache_sniper_weapon_stats(const Weapon& weapon);
	Entity get_sniper_player_entity() const;

	// OpenGL window handle
	GLFWwindow* window;

	// Game state
	RenderSystem* renderer;
	DamageSystem* damage_system;
	SpawningSystem* spawning_system;
	ShootingSystem* shooting_system;
	InputSystem* input_system;
	MovementSystem* movement_system;
	CleanupSystem* cleanup_system;
	ScoreSystem* score_system;
	AudioSystem* audio_system;
	FlickerSystem* flicker_system;
	MenuSystem* menu_system;
	AISystem* ai_system;
	AnimationSystem* animation_system;
	AttachSystem* attach_system;
	TutorialSystem* tutorial_system;
	HUDSystem* hud_system;
	DamageSkinSystem* damage_skin_system;
	AttributeSystem* attribute_system;
	HealthBarSystem* health_bar_system;
	ParticleSystem* particle_system;
	BlackHoleSystem* black_hole_system;

	float current_speed;
	Entity player;

	// C++ random number generator
	std::default_random_engine rng;
	std::uniform_real_distribution<float> uniform_dist; // number between 0..1

	float freeze_timer = 0.f;
	bool quit_requested = false;  // Flag to signal clean exit from main game loop

    void switch_to_advanced_mode();
    void switch_to_basic_mode();
};
