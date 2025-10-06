// Header
#include "world_system.hpp"
#include "world_init.hpp"

// stlib
#include <cassert>
#include <sstream>
#include <cmath>
#include <iostream>
#include <algorithm>
#include <random>

#include "physics_system.hpp"
#include "damage_system.hpp"
#include "spawning_system.hpp"
#include "shooting_system.hpp"
#include "input_system.hpp"
#include "movement_system.hpp"
#include "cleanup_system.hpp"

/* Game configuration */
const float PLAYER_DRAG_COEF_BASIC = 10000.f;
const float PLAYER_DRAG_COEF_ADVANCED = 0.5f;
const vec2  PLAYER_GUNPOINT_OFFSET = { 75.f, 0.f };
const vec3 PLAYER_ALIVE_COLOR = { 1.f, 0.8f, 0.8f };
const float LIGHTUP_DURATION_MS = 1000.f;
/* End Game configuration */

float player_drag_coef = PLAYER_DRAG_COEF_BASIC;

// create the underwater world
WorldSystem::WorldSystem()
	: points(0) {
	// Seeding rng with random device
	rng = std::default_random_engine(std::random_device()());
	
	// Create systems
	damage_system = new DamageSystem();
	spawning_system = new SpawningSystem();
	shooting_system = new ShootingSystem();
	input_system = new InputSystem();
	movement_system = new MovementSystem();
	cleanup_system = new CleanupSystem();
}

WorldSystem::~WorldSystem() {
	
	// Destroy systems
	if (damage_system != nullptr)
		delete damage_system;
	if (spawning_system != nullptr)
		delete spawning_system;
	if (shooting_system != nullptr)
		delete shooting_system;
	if (input_system != nullptr)
		delete input_system;
	if (movement_system != nullptr)
		delete movement_system;
	if (cleanup_system != nullptr)
		delete cleanup_system;
	
	// destroy music components
	if (background_music != nullptr)
		Mix_FreeMusic(background_music);
	if (player_dead_sound != nullptr)
		Mix_FreeChunk(player_dead_sound);
	if (player_eat_sound != nullptr)
		Mix_FreeChunk(player_eat_sound);
	if (player_shoot_sound != nullptr)
		Mix_FreeChunk(player_shoot_sound);

	Mix_CloseAudio();

	// Destroy all created components
	registry.clear_all_components();

	// Close the window
	glfwDestroyWindow(window);
}

// Debugging
namespace {
	void glfw_err_cb(int error, const char *desc) {
		fprintf(stderr, "%d: %s", error, desc);
	}
}

// World initialization
// Note, this has a lot of OpenGL specific things, could be moved to the renderer
GLFWwindow* WorldSystem::create_window() {
	///////////////////////////////////////
	// Initialize GLFW
	glfwSetErrorCallback(glfw_err_cb);
	if (!glfwInit()) {
		fprintf(stderr, "Failed to initialize GLFW");
		return nullptr;
	}

	//-------------------------------------------------------------------------
	// If you are on Linux or Windows, you can change these 2 numbers to 4 and 3 and
	// enable the glDebugMessageCallback to have OpenGL catch your mistakes for you.
	// GLFW / OGL Initialization
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
	glfwWindowHint(GLFW_OPENGL_DEBUG_CONTEXT, GL_TRUE);
#if __APPLE__
	glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif
	glfwWindowHint(GLFW_RESIZABLE, 0);

	// Create the main window (for rendering, keyboard, and mouse input)
	window = glfwCreateWindow(window_width_px, window_height_px, "Player Game Assignment", nullptr, nullptr);
	if (window == nullptr) {
		fprintf(stderr, "Failed to glfwCreateWindow");
		return nullptr;
	}

	// Setting callbacks to member functions (that's why the redirect is needed)
	// Input is handled using GLFW, for more info see
	// http://www.glfw.org/docs/latest/input_guide.html
	glfwSetWindowUserPointer(window, this);
	auto key_redirect = [](GLFWwindow* wnd, int _0, int _1, int _2, int _3) { ((WorldSystem*)glfwGetWindowUserPointer(wnd))->on_key(_0, _1, _2, _3); };
	auto cursor_pos_redirect = [](GLFWwindow* wnd, double _0, double _1) { ((WorldSystem*)glfwGetWindowUserPointer(wnd))->on_mouse_move({ _0, _1 }); };
	auto mouse_button_redirect = [](GLFWwindow* wnd, int _0, int _1, int _2) { ((WorldSystem*)glfwGetWindowUserPointer(wnd))->on_mouse_button(_0, _1, _2); };
	glfwSetKeyCallback(window, key_redirect);
	glfwSetCursorPosCallback(window, cursor_pos_redirect);
	glfwSetMouseButtonCallback(window, mouse_button_redirect);

	//////////////////////////////////////
	// Loading music and sounds with SDL
	if (SDL_Init(SDL_INIT_AUDIO) < 0) {
		fprintf(stderr, "Failed to initialize SDL Audio");
		return nullptr;
	}
	if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 2048) == -1) {
		fprintf(stderr, "Failed to open audio device");
		return nullptr;
	}

	background_music = Mix_LoadMUS(audio_path("music.wav").c_str());
	player_dead_sound = Mix_LoadWAV(audio_path("death.wav").c_str());
	player_eat_sound = Mix_LoadWAV(audio_path("eat_sound.wav").c_str());
	player_shoot_sound = Mix_LoadWAV(audio_path("shoot.wav").c_str());

	if (background_music == nullptr || player_dead_sound == nullptr || player_eat_sound == nullptr || player_shoot_sound == nullptr) {
		fprintf(stderr, "Failed to load sounds\n %s\n %s\n %s\n %s\n make sure the data directory is present",
			audio_path("music.wav").c_str(),
			audio_path("death.wav").c_str(),
			audio_path("eat_sound.wav").c_str(),
			audio_path("shoot.wav").c_str());
		return nullptr;
	}

	return window;
}

void WorldSystem::init(RenderSystem* renderer_arg) {
	this->renderer = renderer_arg;
	// Playing background music indefinitely
	Mix_PlayMusic(background_music, -1);
	fprintf(stderr, "Loaded music\n");

	// Set all states to default
    restart_game();
}

// Update our game world
bool WorldSystem::step(float elapsed_ms_since_last_update) {
	// Updating window title with points
	std::stringstream title_ss;
	title_ss << "Points: " << points;
	glfwSetWindowTitle(window, title_ss.str().c_str());

	// Update movement
	movement_system->update_player_movement(player, input_system, elapsed_ms_since_last_update,
	                                        window_width_px, window_height_px);
	
	// Update shooting systems
	vec2 mouse_pos = input_system->get_mouse_position();
	bool mouse_held = input_system->is_mouse_button_held(GLFW_MOUSE_BUTTON_LEFT);
	shooting_system->update_player_shooting(elapsed_ms_since_last_update, player, mouse_pos,
	                                        mouse_held, renderer, player_shoot_sound);
	shooting_system->update_enemy_shooting(elapsed_ms_since_last_update, player, renderer);
	
	// Remove debug info from the last step
	while (registry.debugComponents.entities.size() > 0)
	    registry.remove_all_components_of(registry.debugComponents.entities.back());

	// Cleanup off-screen entities
	cleanup_system->remove_offscreen_entities(window_width_px, window_height_px);

	// Spawn entities
	spawning_system->update_spawning(elapsed_ms_since_last_update, renderer, current_speed,
	                                  window_width_px, window_height_px);

	// Process death timers and check for game restart
	if (cleanup_system->process_death_timers(elapsed_ms_since_last_update, player_dead_sound)) {
		restart_game();
		return true;
	}

	// Update and remove expired light-up effects
	cleanup_system->update_lightup_effects(elapsed_ms_since_last_update);

	return true;
}

// Reset the world state to its initial state
void WorldSystem::restart_game() {
	// Reset points
	points = 0;

	// Debugging for memory/component leaks
	registry.list_all_components();
	printf("Restarting\n");

	// Reset the game speed
	current_speed = 1.f;

	// Remove all entities that we created
	// All that have a motion, we could also iterate over all fish, cruisers, ... but that would be more cumbersome
	while (registry.motions.entities.size() > 0)
	    registry.remove_all_components_of(registry.motions.entities.back());

	// Debugging for memory/component leaks
	registry.list_all_components();

	// create a new Player
	player = createPlayer(renderer, { window_width_px * 0.5f, window_height_px * 0.85f});
	registry.colors.insert(player, PLAYER_ALIVE_COLOR);
	// restore player drag_coef
	if (registry.motions.has(player)) {
		Motion& motion = registry.motions.get(player);
		motion.drag_coef = player_drag_coef;
	}

	// Add gun point component directly to the player
	GunPoint& player_gunPoint = registry.gunPoints.emplace(player);
	player_gunPoint.position = PLAYER_GUNPOINT_OFFSET;
	player_gunPoint.angle = 0.f;
}

// Compute collisions between entities
void WorldSystem::handle_collisions() {
	// Damage collisions
	damage_system->handle_damage_collisions(points, player_dead_sound);
	
	// Other collisions
	auto& collisionsRegistry = registry.collisions;
	for (uint i = 0; i < collisionsRegistry.components.size(); i++) {
		Entity entity = collisionsRegistry.entities[i];
		Entity entity_other = collisionsRegistry.components[i].other;

		// Handle Player - Eatable collisions
		if (registry.players.has(entity) && registry.eatables.has(entity_other)) {
			if (!registry.deathTimers.has(entity)) {
				// eat sound, award point, set the LightUp timer
				registry.remove_all_components_of(entity_other);
				Mix_PlayChannel(-1, player_eat_sound, 0);
				++points;

				if (registry.lightUps.has(entity)) {
					registry.lightUps.get(entity).counter_ms = LIGHTUP_DURATION_MS;
				}
				else {
					LightUp& glow = registry.lightUps.emplace(entity);
					glow.counter_ms = LIGHTUP_DURATION_MS;
				}
			}
		}
	}

	// Remove all collisions from this simulation step
	registry.collisions.clear();
}

// Should the game be over ?
bool WorldSystem::is_over() const {
	return bool(glfwWindowShouldClose(window));
}

// On key callback
void WorldSystem::on_key(int key, int, int action, int mod) {
	// key is of 'type' GLFW_KEY_
	// action can be GLFW_PRESS GLFW_RELEASE GLFW_REPEAT

	input_system->handle_keyboard(key, action, mod);

	if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
		glfwSetWindowShouldClose(window, 1);
		return;
	}

	// Resetting game
	if (action == GLFW_RELEASE && key == GLFW_KEY_R) {
		int w, h;
		glfwGetWindowSize(window, &w, &h);

        restart_game();
	}

	// Debugging
	if (key == GLFW_KEY_D) {
		if (action == GLFW_RELEASE)
			debugging.in_debug_mode = false;
		else
			debugging.in_debug_mode = true;
	}

	// Control the current speed with `<` `>`
	if (action == GLFW_RELEASE && (mod & GLFW_MOD_SHIFT) && key == GLFW_KEY_COMMA) {
		current_speed -= 0.1f;
		printf("Current speed = %f\n", current_speed);
	}
	if (action == GLFW_RELEASE && (mod & GLFW_MOD_SHIFT) && key == GLFW_KEY_PERIOD) {
		current_speed += 0.1f;
		printf("Current speed = %f\n", current_speed);
	}
	current_speed = fmax(0.f, current_speed);
}

void WorldSystem::on_mouse_move(vec2 mouse_position) {
	input_system->handle_mouse_move(mouse_position);
}

void WorldSystem::on_mouse_button(int button, int action, int mods) {
	input_system->handle_mouse_button(button, action, mods);
}

void WorldSystem::switch_to_advanced_mode() {
	if (player_drag_coef == PLAYER_DRAG_COEF_ADVANCED) // already in advanced mode
		return;
	player_drag_coef = PLAYER_DRAG_COEF_ADVANCED;
	std::cout << "[Advanced Mode] Player Momentum & Water Drag Enabled" << std::endl;

	// Update the player's drag_coef if it exists
	if (!registry.motions.has(player))
		return;
	Motion& motion = registry.motions.get(player);
	motion.drag_coef = player_drag_coef;
}

void WorldSystem::switch_to_basic_mode() {
	if (player_drag_coef == PLAYER_DRAG_COEF_BASIC) // already in basic mode
		return;
	player_drag_coef = PLAYER_DRAG_COEF_BASIC;
	std::cout << "[Basic Mode] Basic Player Movement Enabled" << std::endl;

	// Update the player's drag_coef if it exists
	if (!registry.motions.has(player))
		return;
	Motion& motion = registry.motions.get(player);
	motion.drag_coef = player_drag_coef;
}
