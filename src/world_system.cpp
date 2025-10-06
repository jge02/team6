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

/* Game configuration */
const size_t MAX_NUM_CRUISERS = 15;
const size_t MAX_NUM_FISH = 5;
const size_t CRUISER_SPAWN_DELAY_MS = 1000 * 3;
const size_t FISH_SPAWN_DELAY_MS = 2500 * 3;

const float PLAYER_MOVE_SPEED = 400.f;
const float PLAYER_DRAG_COEF_BASIC = 10000.f;
const float PLAYER_DRAG_COEF_ADVANCED = 0.5f;
const float PLAYER_DEATH_FLOAT_SPEED = 100.f;
const vec2  PLAYER_GUNPOINT_OFFSET = { 75.f, 0.f };
const vec2 CRUISER_GUNPOINT_OFFSET = { -75.f, 0.f };
const float PLAYER_FIRING_COOLDOWN_MS = 300.f;
const float PLAYER_SHOOT_SPREAD_DEG = 5.0f;
const float ENEMY_SHOOT_SPREAD_DEG = 30.0f;

const float FISH_MOVE_SPEED = PLAYER_MOVE_SPEED * 0.5f;
const float CRUISER_MOVE_SPEED = PLAYER_MOVE_SPEED * 0.75f;
const float LIGHTUP_DURATION_MS = 1000.f;
const float OFFSCREEN_SPAWN_OFFSET = 150.f;
const vec3 PLAYER_ALIVE_COLOR = { 1.f, 0.8f, 0.8f };
const vec3 PLAYER_DEATH_COLOR = { 1.f, 0.2f, 0.2f };

const float PLAYER_BULLET_SPEED = 750.f;

const float CRUISER_BULLET_SPEED = 600.f;
const float CRUISER_FIRING_COOLDOWN_MS = 1000.f;
const float SCREEN_BOUNDARY_MARGIN = 10.f;
/* End Game configuration */

float player_drag_coef = PLAYER_DRAG_COEF_BASIC;
float cruiser_shoot_timer_ms = 0.f;

// create the underwater world
WorldSystem::WorldSystem()
	: points(0)
	, next_cruiser_spawn(0.f)
	, next_fish_spawn(0.f)
	, curr_mouse_position(0.f, 0.f) {
	// Seeding rng with random device
	rng = std::default_random_engine(std::random_device()());
}

WorldSystem::~WorldSystem() {
	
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

	update_player_motion(elapsed_ms_since_last_update);
	update_shooting(elapsed_ms_since_last_update);
	update_cruiser_shooting(elapsed_ms_since_last_update);
	// Remove debug info from the last step
	while (registry.debugComponents.entities.size() > 0)
	    registry.remove_all_components_of(registry.debugComponents.entities.back());

	// Removing out of screen entities
	auto& motions_registry = registry.motions;

	// Remove entities that leave the screen at the bottom
	// Iterate backwards to be able to remove without unterfering with the next object to visit
	// (the containers exchange the last element with the current)
	for (int i = (int)motions_registry.components.size()-1; i>=0; --i) {
	    Motion& motion = motions_registry.components[i];
		Entity entity = motions_registry.entities[i];
		// Check if entity went off bottom of screen
		if (motion.position.y - abs(motion.scale.y) > window_height_px) {
			if(!registry.players.has(entity)) { // don't remove the player
				registry.remove_all_components_of(entity);
			}
		}
	}

	// Remove bullets that go off-screen
	for (int i = (int)motions_registry.components.size()-1; i>=0; --i) {
		Entity entity = motions_registry.entities[i];
		if (registry.bullets.has(entity)) {
			Motion& motion = motions_registry.components[i];
			bool off_screen = motion.position.x < -50.f || 
							  motion.position.x > window_width_px + 50.f ||
							  motion.position.y < -50.f || 
							  motion.position.y > window_height_px + 50.f;
			if (off_screen) {
				registry.remove_all_components_of(entity);
			}
		}
	}

	// spawn new cruisers
	next_cruiser_spawn -= elapsed_ms_since_last_update * current_speed;
	if (registry.deadlys.components.size() <= MAX_NUM_CRUISERS && next_cruiser_spawn < 0.f) {
		// reset timer
		next_cruiser_spawn = (CRUISER_SPAWN_DELAY_MS / 2) + uniform_dist(rng) * (CRUISER_SPAWN_DELAY_MS / 2);
		// create Cruiser with random initial position, moving top to bottom
		float spawn_x = 50.f + uniform_dist(rng) * (window_width_px - 100.f);
		float spawn_y = -OFFSCREEN_SPAWN_OFFSET;
		Entity cruiser = createCruiser(renderer, vec2(spawn_x, spawn_y));
		if (registry.motions.has(cruiser)) {
			Motion& motion = registry.motions.get(cruiser);
			motion.velocity = { 0.f, CRUISER_MOVE_SPEED };
			motion.angle = -M_PI / 2.0f;
		}
		
		// Add gun point component directly to the cruiser
		GunPoint& gunPoint = registry.gunPoints.emplace(cruiser);
		gunPoint.position = CRUISER_GUNPOINT_OFFSET;
		gunPoint.angle = 0.f;
	}

	// spawn fish
	next_fish_spawn -= elapsed_ms_since_last_update * current_speed;
	if (registry.eatables.components.size() <= MAX_NUM_FISH && next_fish_spawn < 0.f) {
		// reset timer
		next_fish_spawn = (FISH_SPAWN_DELAY_MS / 2) + uniform_dist(rng) * (FISH_SPAWN_DELAY_MS / 2);

		// create Fish spawning from top, moving downward
		float spawn_x = 50.f + uniform_dist(rng) * (window_width_px - 100.f);
		float spawn_y = -OFFSCREEN_SPAWN_OFFSET;
		Entity fish = createFish(renderer, vec2(spawn_x, spawn_y));
		if (registry.motions.has(fish)) {
			Motion& motion = registry.motions.get(fish);
			motion.velocity = { 0.f, FISH_MOVE_SPEED };
			motion.angle = -M_PI / 2.0f;
		}
	}

	// Processing the player state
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
	// reduce window brightness if the player is dying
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
	// Loop over all collisions detected by the physics system
	// Note: Physics system creates collision pairs in both directions, so we only need to check one pattern
	auto& collisionsRegistry = registry.collisions;
	for (uint i = 0; i < collisionsRegistry.components.size(); i++) {
		// The entity and its collider
		Entity entity = collisionsRegistry.entities[i];
		Entity entity_other = collisionsRegistry.components[i].other;

		// Handle bullet collisions with survivable entities
		if (registry.bullets.has(entity) && registry.survivables.has(entity_other)) {
			Bullet& bullet = registry.bullets.get(entity);
			
			// Skip if bullet is hitting its owner
			if (bullet.owner == entity_other) {
				continue;
			}
			
			Survivable& survivable = registry.survivables.get(entity_other);
			
			// Apply damage
			survivable.health -= bullet.damage;
			
			// Remove the bullet
			registry.remove_all_components_of(entity);
			
			// Check if entity died
			if (survivable.health <= 0) {
				// If it's the player
				if (registry.players.has(entity_other)) {
					if (!registry.deathTimers.has(entity_other)) {
						registry.deathTimers.emplace(entity_other);
						Mix_PlayChannel(-1, player_dead_sound, 0);
						
						// change the player's orientation and color on death
						if (registry.motions.has(entity_other)) {
							Motion& motion = registry.motions.get(entity_other);
							motion.angle = (float)M_PI;
							motion.velocity = { 0.f, -PLAYER_DEATH_FLOAT_SPEED };
						}
						
						if (registry.colors.has(entity_other)) {
							registry.colors.get(entity_other) = PLAYER_DEATH_COLOR;
						}
					}
				}
				// If it's a cruiser or other enemy
				else if (registry.deadlys.has(entity_other)) {
					registry.remove_all_components_of(entity_other);
					++points; // Award points for destroying enemy
				}
			}
		}
		// Handle Player - Eatable collisions
		else if (registry.players.has(entity) && registry.eatables.has(entity_other)) {
			if (!registry.deathTimers.has(entity)) {
				// chew, count points, and set the LightUp timer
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

	if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
		glfwSetWindowShouldClose(window, 1);
		return;
	}

	bool key_pressed = (action == GLFW_PRESS || action == GLFW_REPEAT);
	//bool key_released = (action == GLFW_RELEASE);

	switch (key) {
	case GLFW_KEY_W:
		key_states.up = key_pressed;
		break;
	case GLFW_KEY_S:
		key_states.down = key_pressed;
		break;
	case GLFW_KEY_A:
		key_states.left = key_pressed;
		break;
	case GLFW_KEY_D:
		key_states.right = key_pressed;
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
	// Store the current mouse position
	curr_mouse_position = mouse_position;
}

void WorldSystem::on_mouse_button(int button, int action, int mods) {
	if (button == GLFW_MOUSE_BUTTON_LEFT) {
		if (action == GLFW_PRESS) {
			mouse_left_button_held = true;
		}
		else if (action == GLFW_RELEASE) {
			mouse_left_button_held = false;
		}
	}
}

void WorldSystem::update_shooting(float elapsed_ms) {
	// Update shoot cooldown
	if (shoot_cooldown_ms > 0.f) {
		shoot_cooldown_ms -= elapsed_ms;
	}

	// Check if we should shoot
	if (!mouse_left_button_held)
		return;
	if (shoot_cooldown_ms > 0.f)
		return;

	// Check if player exists and is alive
	if (!registry.motions.has(player))
		return;
	if (registry.deathTimers.has(player))
		return;
	if (!registry.gunPoints.has(player))
		return;

	Motion& player_motion = registry.motions.get(player);
	GunPoint& gunPoint = registry.gunPoints.get(player);

	// Calculate gun point world position (relative to player position and rotation)
	float cos_angle = cosf(player_motion.angle);
	float sin_angle = sinf(player_motion.angle);
	vec2 gun_world_pos = {
		player_motion.position.x + gunPoint.position.x * cos_angle - gunPoint.position.y * sin_angle,
		player_motion.position.y + gunPoint.position.x * sin_angle + gunPoint.position.y * cos_angle
	};

	// Calculate direction from gun point to mouse
	vec2 direction = curr_mouse_position - gun_world_pos;
	float distance = sqrtf(direction.x * direction.x + direction.y * direction.y);
	
	// Normalize direction and set bullet speed
	if (distance > 0.001f) {
		direction.x /= distance;
		direction.y /= distance;
		
		// Add random spread of shooting angle
		float spread_radians = (uniform_dist(rng) * 2.0f - 1.0f) * PLAYER_SHOOT_SPREAD_DEG * (M_PI / 180.0f);
		
		// Apply rotation to direction vector
		float cos_spread = cosf(spread_radians);
		float sin_spread = sinf(spread_radians);
		vec2 spread_direction = {
			direction.x * cos_spread - direction.y * sin_spread,
			direction.x * sin_spread + direction.y * cos_spread
		};
		
		vec2 bullet_velocity = { spread_direction.x * PLAYER_BULLET_SPEED, spread_direction.y * PLAYER_BULLET_SPEED };

		// Spawn bullet at gun point position
		createBullet(renderer, gun_world_pos, bullet_velocity, player);

		// Set firing cooldown
		shoot_cooldown_ms = PLAYER_FIRING_COOLDOWN_MS;
		Mix_PlayChannel(-1, player_shoot_sound, 0);
	}
}

void WorldSystem::update_cruiser_shooting(float elapsed_ms) {
	cruiser_shoot_timer_ms -= elapsed_ms;
	if (cruiser_shoot_timer_ms > 0.f) {
		return;
	}

	// fire one bullet from each cruiser towards the player
	for (uint i = 0; i < registry.deadlys.entities.size(); i++) {
		Entity cruiser = registry.deadlys.entities[i];

		// skip bullets
		if (registry.bullets.has(cruiser)) {
			continue;
		}
		if (!registry.motions.has(cruiser)) {
			continue;
		}

		// Check if this cruiser has a gun point component
		if (!registry.gunPoints.has(cruiser)) {
			continue; // No gun point for this cruiser
		}

		Motion& cruiser_motion = registry.motions.get(cruiser);
		GunPoint& gunPoint = registry.gunPoints.get(cruiser);

		// Calculate gun point world position (relative to cruiser position and rotation)
		float cos_angle = cosf(cruiser_motion.angle);
		float sin_angle = sinf(cruiser_motion.angle);
		vec2 gun_world_pos = {
			cruiser_motion.position.x + gunPoint.position.x * cos_angle - gunPoint.position.y * sin_angle,
			cruiser_motion.position.y + gunPoint.position.x * sin_angle + gunPoint.position.y * cos_angle
		};

		// Calculate direction from cruiser gun point to player
		if (!registry.motions.has(player)) {
			continue; // No player to shoot at
		}
		Motion& player_motion = registry.motions.get(player);
		vec2 direction = player_motion.position - gun_world_pos;
		float distance = sqrtf(direction.x * direction.x + direction.y * direction.y);

		// Normalize direction and apply random spread
		if (distance > 0.001f) {
			direction.x /= distance;
			direction.y /= distance;

			// Add random spread to shooting angle
			float spread_radians = (uniform_dist(rng) * 2.0f - 1.0f) * ENEMY_SHOOT_SPREAD_DEG * (M_PI / 180.0f);

			// Apply rotation to direction vector
			float cos_spread = cosf(spread_radians);
			float sin_spread = sinf(spread_radians);
			vec2 spread_direction = {
				direction.x * cos_spread - direction.y * sin_spread,
				direction.x * sin_spread + direction.y * cos_spread
			};

			// Spawn bullet at gun point position, heading towards player with spread
			vec2 vel = { spread_direction.x * CRUISER_BULLET_SPEED, spread_direction.y * CRUISER_BULLET_SPEED };
			Entity enemyBullet = createBullet(renderer, gun_world_pos, vel, cruiser);
			registry.deadlys.emplace(enemyBullet); // only enemy bullets kill the player
		}
	}
	cruiser_shoot_timer_ms = CRUISER_FIRING_COOLDOWN_MS;
}


void WorldSystem::update_player_motion(float elapsed_ms) {
	if (!registry.motions.has(player))
		return;
	Motion& motion = registry.motions.get(player);

	if (registry.deathTimers.has(player))
		return;
	
	// Update salmon angle to always face the mouse pointer
	vec2 player_to_mouse = curr_mouse_position - motion.position;
	float distance_squared = powf(player_to_mouse.x, 2) + powf(player_to_mouse.y, 2);
	if (distance_squared > 0.001f) {
		motion.angle = atan2f(player_to_mouse.y, player_to_mouse.x);
	}
	
	vec2 input_vel_dir = { 0.f, 0.f };	// velocity input for direction only
	vec2 forward_unit = { cosf(motion.angle), sinf(motion.angle) };

	if (key_states.right)
		input_vel_dir += vec2(1.f, 0.f);
	if (key_states.left)
		input_vel_dir += vec2(-1.f, 0.f);
	if (key_states.up)
		input_vel_dir += vec2(0.f, -1.f);
	if (key_states.down)
		input_vel_dir += vec2(0.f, 1.f);

	float magnitude = length(input_vel_dir);
	if (magnitude > 0.f) {
		input_vel_dir /= magnitude;	 // normalize
		motion.velocity = input_vel_dir * PLAYER_MOVE_SPEED;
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

	// Enforce boundary constraints - prevent velocity from pushing player out of bounds
	float half_width = abs(motion.scale.x) * 0.5f;
	float half_height = abs(motion.scale.y) * 0.5f;

	// Player boundary (considered player size)
	float min_x = SCREEN_BOUNDARY_MARGIN + half_width;
	float max_x = window_width_px - SCREEN_BOUNDARY_MARGIN - half_width;
	float min_y = SCREEN_BOUNDARY_MARGIN + half_height;
	float max_y = window_height_px - SCREEN_BOUNDARY_MARGIN - half_height;

	// Predict next position based on current velocity
	float step_seconds = elapsed_ms / 1000.f;
	float next_x = motion.position.x + motion.velocity.x * step_seconds;
	float next_y = motion.position.y + motion.velocity.y * step_seconds;

	// If moving out of bounds, stop movement in that direction
	if (next_x < min_x) {
		motion.position.x = min_x;
		motion.velocity.x = 0.f;
	}
	else if (next_x > max_x) {
		motion.position.x = max_x;
		motion.velocity.x = 0.f;
	}

	if (next_y < min_y) {
		motion.position.y = min_y;
		motion.velocity.y = 0.f;
	}
	else if (next_y > max_y) {
		motion.position.y = max_y;
		motion.velocity.y = 0.f;
	}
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
