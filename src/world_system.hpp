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
private:
	// Input callback functions
	void on_key(int key, int, int action, int mod);
	void on_mouse_move(vec2 pos);
	void on_mouse_button(int button, int action, int mods);

	// restart level
	void restart_game();

	// OpenGL window handle
	GLFWwindow* window;

	// Number of fish eaten by the player, displayed in the window title
	unsigned int points;

	// Game state
	RenderSystem* renderer;
	DamageSystem* damage_system;
	SpawningSystem* spawning_system;
	ShootingSystem* shooting_system;
	float current_speed;
	Entity player;

	// music references
	Mix_Music* background_music;
	Mix_Chunk* player_dead_sound;
	Mix_Chunk* player_eat_sound;
	Mix_Chunk* player_shoot_sound;

	// C++ random number generator
	std::default_random_engine rng;
	std::uniform_real_distribution<float> uniform_dist; // number between 0..1

	struct KeyState {
		bool up = false;
		bool down = false;
		bool left = false;
		bool right = false;
	} key_states;

	vec2 curr_mouse_position;
	bool mouse_left_button_held = false;

	void update_player_motion(float elapsed_ms);
    void switch_to_advanced_mode();
    void switch_to_basic_mode();
};
