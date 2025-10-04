// Header
#include "world_system.hpp"
#include "world_init.hpp"

// stlib
#include <cassert>
#include <sstream>
#include <cmath>
#include <iostream>
#include <algorithm>

#include "physics_system.hpp"

/* Game configuration */
const size_t MAX_NUM_EELS = 15;
const size_t MAX_NUM_FISH = 5;
const size_t EEL_SPAWN_DELAY_MS = 2000 * 3;
const size_t FISH_SPAWN_DELAY_MS = 5000 * 3;

const float SALMON_MOVE_SPEED = 250.f;
const float SALMON_DRAG_COEF_BASIC = 10000.f;
const float SALMON_DRAG_COEF_ADVANCED = 0.5f;
const float FISH_MOVE_SPEED = SALMON_MOVE_SPEED * 0.5f;
const float EEL_MOVE_SPEED = SALMON_MOVE_SPEED * 0.75f;
const float SALMON_DEATH_FLOAT_SPEED = 100.f;
const float LIGHTUP_DURATION_MS = 1000.f;
const float OFFSCREEN_SPAWN_OFFSET = 150.f;
const vec3 SALMON_ALIVE_COLOR = { 1.f, 0.8f, 0.8f };
const vec3 SALMON_DEATH_COLOR = { 1.f, 0.2f, 0.2f };
/* End Game configuration */

float salmon_drag_coef = SALMON_DRAG_COEF_BASIC;

// create the underwater world
WorldSystem::WorldSystem()
	: points(0)
	, next_eel_spawn(0.f)
	, next_fish_spawn(0.f) {
	// Seeding rng with random device
	rng = std::default_random_engine(std::random_device()());
}

WorldSystem::~WorldSystem() {
	
	// destroy music components
	if (background_music != nullptr)
		Mix_FreeMusic(background_music);
	if (salmon_dead_sound != nullptr)
		Mix_FreeChunk(salmon_dead_sound);
	if (salmon_eat_sound != nullptr)
		Mix_FreeChunk(salmon_eat_sound);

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
	window = glfwCreateWindow(window_width_px, window_height_px, "Salmon Game Assignment", nullptr, nullptr);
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
	glfwSetKeyCallback(window, key_redirect);
	glfwSetCursorPosCallback(window, cursor_pos_redirect);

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
	salmon_dead_sound = Mix_LoadWAV(audio_path("death_sound.wav").c_str());
	salmon_eat_sound = Mix_LoadWAV(audio_path("eat_sound.wav").c_str());

	if (background_music == nullptr || salmon_dead_sound == nullptr || salmon_eat_sound == nullptr) {
		fprintf(stderr, "Failed to load sounds\n %s\n %s\n %s\n make sure the data directory is present",
			audio_path("music.wav").c_str(),
			audio_path("death_sound.wav").c_str(),
			audio_path("eat_sound.wav").c_str());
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

	update_salmon_motion(elapsed_ms_since_last_update);

	// Remove debug info from the last step
	while (registry.debugComponents.entities.size() > 0)
	    registry.remove_all_components_of(registry.debugComponents.entities.back());

	// Removing out of screen entities
	auto& motions_registry = registry.motions;

	// Remove entities that leave the screen on the left side
	// Iterate backwards to be able to remove without unterfering with the next object to visit
	// (the containers exchange the last element with the current)
	for (int i = (int)motions_registry.components.size()-1; i>=0; --i) {
	    Motion& motion = motions_registry.components[i];
		if (motion.position.x + abs(motion.scale.x) < 0.f) {
			if(!registry.players.has(motions_registry.entities[i])) // don't remove the player
				registry.remove_all_components_of(motions_registry.entities[i]);
		}
	}

	// spawn new eels
	next_eel_spawn -= elapsed_ms_since_last_update * current_speed;
	if (registry.deadlys.components.size() <= MAX_NUM_EELS && next_eel_spawn < 0.f) {
		// reset timer
		next_eel_spawn = (EEL_SPAWN_DELAY_MS / 2) + uniform_dist(rng) * (EEL_SPAWN_DELAY_MS / 2);

		// create Eel with random initial position
		float spawn_x = window_width_px + OFFSCREEN_SPAWN_OFFSET;
		float spawn_y = 50.f + uniform_dist(rng) * (window_height_px - 100.f);
		Entity eel = createEel(renderer, vec2(spawn_x, spawn_y));
		if (registry.motions.has(eel)) {
			Motion& motion = registry.motions.get(eel);
			motion.velocity = { -EEL_MOVE_SPEED, 0.f };
		}
	}

	// spawn fish
	next_fish_spawn -= elapsed_ms_since_last_update * current_speed;
	if (registry.eatables.components.size() <= MAX_NUM_FISH && next_fish_spawn < 0.f) {
		// reset timer
		next_fish_spawn = (FISH_SPAWN_DELAY_MS / 2) + uniform_dist(rng) * (FISH_SPAWN_DELAY_MS / 2);

		// create Fish with random initial position
		float spawn_x = window_width_px + OFFSCREEN_SPAWN_OFFSET;
		float spawn_y = 50.f + uniform_dist(rng) * (window_height_px - 100.f);
		Entity fish = createFish(renderer, vec2(spawn_x, spawn_y));
		if (registry.motions.has(fish)) {
			Motion& motion = registry.motions.get(fish);
			motion.velocity = { -FISH_MOVE_SPEED, 0.f };
		}
	}

	// !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
	// TODO A2: HANDLE EGG SPAWN HERE
	// DON'T WORRY ABOUT THIS UNTIL ASSIGNMENT 2
	// !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!

	// Processing the salmon state
	assert(registry.screenStates.components.size() <= 1);
    ScreenState &screen = registry.screenStates.components[0];

    float min_counter_ms = 3000.f;
	for (Entity entity : registry.deathTimers.entities) {
		// progress timer
		DeathTimer& counter = registry.deathTimers.get(entity);
		counter.counter_ms -= elapsed_ms_since_last_update;
		if(counter.counter_ms < min_counter_ms){
		    min_counter_ms = counter.counter_ms;
		}

		// restart the game once the death timer expired
		if (counter.counter_ms < 0) {
			registry.deathTimers.remove(entity);
			screen.darken_screen_factor = 0;
            restart_game();
			return true;
		}
	}
	// reduce window brightness if the salmon is dying
	screen.darken_screen_factor = 1 - min_counter_ms / 3000;

	for (int i = (int)registry.lightUps.components.size() - 1; i >= 0; --i) {
		LightUp& timer = registry.lightUps.components[i];
		timer.counter_ms -= elapsed_ms_since_last_update;
		Entity entity = registry.lightUps.entities[i];
		std::cout << "[LightUp] entity " << (unsigned int)entity << " timer: " << timer.counter_ms << "ms" << std::endl;
		if (timer.counter_ms <= 0.f) {
			registry.lightUps.remove(entity);
		}
	}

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
	// All that have a motion, we could also iterate over all fish, eels, ... but that would be more cumbersome
	while (registry.motions.entities.size() > 0)
	    registry.remove_all_components_of(registry.motions.entities.back());

	// Debugging for memory/component leaks
	registry.list_all_components();

	// create a new Salmon
	player_salmon = createSalmon(renderer, { window_width_px * 0.15f, window_height_px * 0.15f});
	registry.colors.insert(player_salmon, SALMON_ALIVE_COLOR);
	// restore salmon drag_coef
	if (registry.motions.has(player_salmon)) {
		Motion& motion = registry.motions.get(player_salmon);
		motion.drag_coef = salmon_drag_coef;
	}

	// !! TODO A2: Enable static eggs on the ground, for reference
	// Create eggs on the floor, use this for reference
	/*
	for (uint i = 0; i < 20; i++) {
		int w, h;
		glfwGetWindowSize(window, &w, &h);
		float radius = 30 * (uniform_dist(rng) + 0.3f); // range 0.3 .. 1.3
		Entity egg = createEgg({ uniform_dist(rng) * w, h - uniform_dist(rng) * 20 },
			         { radius, radius });
		float brightness = uniform_dist(rng) * 0.5 + 0.5;
		registry.colors.insert(egg, { brightness, brightness, brightness});
	}
	*/
}

// Compute collisions between entities
void WorldSystem::handle_collisions() {
	// Loop over all collisions detected by the physics system
	auto& collisionsRegistry = registry.collisions;
	for (uint i = 0; i < collisionsRegistry.components.size(); i++) {
		// The entity and its collider
		Entity entity = collisionsRegistry.entities[i];
		Entity entity_other = collisionsRegistry.components[i].other;

		// for now, we are only interested in collisions that involve the salmon
		if (registry.players.has(entity)) {
			//Player& player = registry.players.get(entity);

			// Checking Player - Deadly collisions
			if (registry.deadlys.has(entity_other)) {
				// initiate death unless already dying
				if (!registry.deathTimers.has(entity)) {
					// Scream, reset timer, and make the salmon sink
					registry.deathTimers.emplace(entity);
					Mix_PlayChannel(-1, salmon_dead_sound, 0);

					// change the salmon's orientation and color on death
					if (registry.motions.has(entity)) {
						Motion& motion = registry.motions.get(entity);
						motion.angle = (float)M_PI;
						motion.velocity = { 0.f, -SALMON_DEATH_FLOAT_SPEED };
					}

					if (registry.colors.has(entity)) {
						registry.colors.get(entity) = SALMON_DEATH_COLOR;
					}
				}
			}
			// Checking Player - Eatable collisions
			else if (registry.eatables.has(entity_other)) {
				if (!registry.deathTimers.has(entity)) {
					// chew, count points, and set the LightUp timer
					registry.remove_all_components_of(entity_other);
					Mix_PlayChannel(-1, salmon_eat_sound, 0);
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

	if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
		glfwSetWindowShouldClose(window, 1);
		return;
	}

	bool key_pressed = (action == GLFW_PRESS || action == GLFW_REPEAT);
	//bool key_released = (action == GLFW_RELEASE);

	switch (key) {
	case GLFW_KEY_UP:
		key_states.up = key_pressed;
		break;
	case GLFW_KEY_DOWN:
		key_states.down = key_pressed;
		break;
	case GLFW_KEY_LEFT:
		key_states.left = key_pressed;
		break;
	case GLFW_KEY_RIGHT:
		key_states.right = key_pressed;
		break;
	case GLFW_KEY_A:
		switch_to_advanced_mode();
		break;
	case GLFW_KEY_B:
		switch_to_basic_mode();
		break;
	default:
		break;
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
	if (!registry.motions.has(player_salmon))
		return;

	if (registry.deathTimers.has(player_salmon))
		return;

	Motion& motion = registry.motions.get(player_salmon);
	vec2 player_to_mouse = mouse_position - motion.position;
	float distance_squared = powf(player_to_mouse.x, 2) + powf(player_to_mouse.y, 2);
	if (distance_squared > 0.001f) {
		motion.angle = atan2f(player_to_mouse.y, player_to_mouse.x);
	}
}

void WorldSystem::update_salmon_motion(float elapsed_ms) {
	if (!registry.motions.has(player_salmon))
		return;
	Motion& motion = registry.motions.get(player_salmon);

	if (registry.deathTimers.has(player_salmon))
		return;
	
	vec2 input_vel_dir = { 0.f, 0.f };	// velocity input for direction only
	vec2 forward_unit = { cosf(motion.angle), sinf(motion.angle) };

	if (key_states.right)
		input_vel_dir += forward_unit;
	if (key_states.left)
		input_vel_dir -= forward_unit;
	if (key_states.up)
		input_vel_dir += vec2(0.f, -1.f);
	if (key_states.down)
		input_vel_dir += vec2(0.f, 1.f);

	float magnitude = length(input_vel_dir);
	if (magnitude > 0.f) {
		input_vel_dir /= magnitude;	 // normalize
		motion.velocity = input_vel_dir * SALMON_MOVE_SPEED;
	}
	else {
		float elapsed_sec = elapsed_ms / 1000.f;
		if (motion.drag_coef > 0.f && elapsed_sec > 0.f) {	// validate to be positive
			float speed = length(motion.velocity);
			if (speed > 0.f) {
				float drag_factor = std::max(0.f, 1.f - motion.drag_coef * elapsed_sec);
				motion.velocity *= drag_factor;
				if (length(motion.velocity) < 1.f)	// threshold to zero
					motion.velocity -= motion.velocity;
			}
		}
	}
}

void WorldSystem::switch_to_advanced_mode() {
	if (salmon_drag_coef == SALMON_DRAG_COEF_ADVANCED) // already in advanced mode
		return;
	salmon_drag_coef = SALMON_DRAG_COEF_ADVANCED;
	std::cout << "[Advanced Mode] Salmon Momentum & Water Drag Enabled" << std::endl;

	// Update the salmon's drag_coef if it exists
	if (!registry.motions.has(player_salmon))
		return;
	Motion& motion = registry.motions.get(player_salmon);
	motion.drag_coef = salmon_drag_coef;
}

void WorldSystem::switch_to_basic_mode() {
	if (salmon_drag_coef == SALMON_DRAG_COEF_BASIC) // already in basic mode
		return;
	salmon_drag_coef = SALMON_DRAG_COEF_BASIC;
	std::cout << "[Basic Mode] Basic Salmon Movement Enabled" << std::endl;

	// Update the salmon's drag_coef if it exists
	if (!registry.motions.has(player_salmon))
		return;
	Motion& motion = registry.motions.get(player_salmon);
	motion.drag_coef = salmon_drag_coef;
}
