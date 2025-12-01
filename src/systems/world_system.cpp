// Header
#include "world_system.hpp"
#include "world_init.hpp"

// stlib
#include <sstream>
#include <cmath>
#include <iostream>
#include <algorithm>
#include <random>
#include <unordered_map>
#include <limits>

#include "physics_system.hpp"
#include "damage_system.hpp"
#include "spawning_system.hpp"
#include "shooting_system.hpp"
#include "input_system.hpp"
#include "movement_system.hpp"
#include "cleanup_system.hpp"
#include "score_system.hpp"
#include "audio_system.hpp"
#include "flicker_system.hpp"
#include "menu_system.hpp"
#include "animation_system.hpp"
#include "game_config.hpp"
#include "components.hpp"
#include "ai_system.hpp"
#include "attach_system.hpp"
#include "tutorial_system.hpp"
#include "hud_system.hpp"
#include "damage_skin_system.hpp"
#include "attribute_system.hpp"
#include "health_bar_system.hpp"
#include "particle_system.hpp"
#include "black_hole_system.hpp"

using namespace GameConfig;


float player_drag_coef = PLAYER_DRAG_COEF_BASIC;

// create the space world
WorldSystem::WorldSystem() {
	// Seeding rng with random device
	rng = std::default_random_engine(std::random_device()());

	// Create systems
	damage_system = new DamageSystem(&rng);
	damage_system->set_renderer(renderer);
	spawning_system = new SpawningSystem(&rng);
	shooting_system = new ShootingSystem(&rng);
	input_system = new InputSystem();
	movement_system = new MovementSystem(&rng);
	cleanup_system = new CleanupSystem();
	score_system = nullptr; // Initialized in create_window
	audio_system = new AudioSystem();
	flicker_system = new FlickerSystem();
	menu_system = new MenuSystem();
	ai_system = new AISystem();
	animation_system = new AnimationSystem();
	attach_system = new AttachSystem();
	tutorial_system = new TutorialSystem();
	hud_system = new HUDSystem();
	damage_skin_system = new DamageSkinSystem();
	attribute_system = new AttributeSystem();
	health_bar_system = new HealthBarSystem(); 
	particle_system = new ParticleSystem();
	black_hole_system = new BlackHoleSystem();

	damage_system->set_tutorial_system(tutorial_system);
	shooting_system->set_tutorial_system(tutorial_system);

	freeze_timer = 0.f;
}

WorldSystem::~WorldSystem() {

	// Destroy systems
	delete damage_system;
	delete spawning_system;
	delete shooting_system;
	delete input_system;
	delete movement_system;
	delete cleanup_system;
	delete score_system;
	delete audio_system;
	delete flicker_system;
	delete menu_system;
	delete ai_system;
	delete animation_system;
	delete attach_system;
	delete tutorial_system;
	delete hud_system;
	delete damage_skin_system;
	delete attribute_system;
	delete health_bar_system;
	delete particle_system;
	delete black_hole_system;

	Mix_CloseAudio();
	SDL_Quit();  // Clean up SDL subsystems

	// Destroy all created components
	registry.clear_all_components();

	// Close the window
	glfwDestroyWindow(window);
	glfwTerminate();  // Clean up GLFW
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
	window = glfwCreateWindow(window_width_px, window_height_px, GameConfig::WINDOW_TITLE, nullptr, nullptr);
	if (window == nullptr) {
		fprintf(stderr, "Failed to glfwCreateWindow");
		return nullptr;
	}

	// Hide the mouse cursor
	glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_HIDDEN);

	// Setting callbacks to member functions (that's why the redirect is needed)
	// Input is handled using GLFW, for more info see
	// http://www.glfw.org/docs/latest/input_guide.html
	glfwSetWindowUserPointer(window, this);
	auto key_redirect = [](GLFWwindow* wnd, int _0, int _1, int _2, int _3) { ((WorldSystem*)glfwGetWindowUserPointer(wnd))->on_key(_0, _1, _2, _3); };
	auto cursor_pos_redirect = [](GLFWwindow* wnd, double _0, double _1) { ((WorldSystem*)glfwGetWindowUserPointer(wnd))->on_mouse_move({ _0, _1 }); };
	auto mouse_button_redirect = [](GLFWwindow* wnd, int _0, int _1, int _2) { ((WorldSystem*)glfwGetWindowUserPointer(wnd))->on_mouse_button(_0, _1, _2); };
	auto scroll_redirect = [](GLFWwindow* wnd, double _0, double _1) { ((WorldSystem*)glfwGetWindowUserPointer(wnd))->on_mouse_scroll(_0, _1); };
	glfwSetKeyCallback(window, key_redirect);
	glfwSetCursorPosCallback(window, cursor_pos_redirect);
	glfwSetMouseButtonCallback(window, mouse_button_redirect);
	glfwSetScrollCallback(window, scroll_redirect);

	//////////////////////////////////////
	// Loading music and sounds with SDL
	if (SDL_Init(SDL_INIT_AUDIO) < 0) {
		fprintf(stderr, "Failed to initialize SDL Audio: %s\n", SDL_GetError());
		return nullptr;
	}
	
	if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 2048) == -1) {
		fprintf(stderr, "Failed to open audio device: %s\n", Mix_GetError());
		return nullptr;
	}
	
	Mix_AllocateChannels(MAX_AUDIO_CHANNELS);

	// Load audio using audio system
	audio_system->load_music("menu", audio_path("space_bgm.wav"));  // Menu music
	audio_system->load_music("battle", audio_path("background_music.wav"));  // Normal battle music
	// Use menu music for boss (more dramatic than battle music)
	audio_system->load_music("boss", audio_path("boss.wav"));  // Boss battle - using menu music for now

	
	audio_system->load_sound("collision_damage", audio_path("collision_damage.wav"));
	audio_system->load_sound("eat", audio_path("eat_sound.wav"));
	audio_system->load_sound("shoot", audio_path("shoot.wav"));
	audio_system->load_sound("enemyDeath", audio_path("enemy_death.wav"));
	audio_system->load_sound("ricochet", audio_path("Ricochet2.wav"));
	audio_system->load_sound("player_death", audio_path("player_death.wav"));
	audio_system->load_sound("hit_shell", audio_path("Damage.wav"));
	audio_system->load_sound("block_shell", audio_path("block_shell.wav"));
	audio_system->load_sound("shield_enable", audio_path("shield_enable.wav"));
	audio_system->load_sound("shield_break", audio_path("shield_break.wav"));
	// Load freeze power-up sounds
	audio_system->load_sound("time_freeze", audio_path("time_freeze.wav"));
	audio_system->load_sound("count_down", audio_path("count_down.wav"));
	audio_system->load_sound("times_up", audio_path("times_up.wav"));
	
	score_system = new ScoreSystem(window);

	black_hole_system->set_dependencies(damage_system, audio_system, score_system);

	return window;
}

void WorldSystem::init(RenderSystem* renderer_arg) {
	this->renderer = renderer_arg;
	// Playing background music indefinitely
	audio_system->play_music("menu");
	fprintf(stderr, "Loaded music\n");

	// Initialize menu system
	menu_system->init(renderer_arg);
	menu_system->set_score_system(score_system);
	menu_system->set_world_system(this);

	// Set audio system for spawning system (for boss music)
	spawning_system->set_audio_system(audio_system);
	// Initialize tutorial system
	tutorial_system->init(renderer_arg, hud_system);

	// Don't start game immediately - let menu system handle it
	// restart_game() will be called when player chooses to start
}

// Update our game world
bool WorldSystem::step(float elapsed_ms_since_last_update) {
	// Update menu system first
	menu_system->step(elapsed_ms_since_last_update);
	
	// Handle state transitions
	static GameState previous_state = GameState::MAIN_MENU;
	GameState current_state = menu_system->getCurrentState();
	// Add dynamic color tint to water shader ONLY in main menu and pause menu
	static float menu_time = 0.f;
	if (current_state == GameState::MAIN_MENU || current_state == GameState::PAUSED) {
		// Only in actual menu screens
		menu_time += elapsed_ms_since_last_update / 1000.f;
		if (!registry.screenStates.components.empty()) {
			ScreenState& screen = registry.screenStates.components[0];
			// Create dramatic color cycle with larger range
			// Keep the menu bright by biasing the tint towards lighter values
			float r = 0.7f + 0.3f * sin(menu_time * 0.8f);   // 0.4 ~ 1.0
			float g = 0.65f + 0.25f * sin(menu_time * 1.2f); // 0.4 ~ 0.9
			float b = 0.8f + 0.2f * sin(menu_time * 0.6f);   // 0.6 ~ 1.0
			screen.color_tint = { r, g, b };
		}
	}
	// NOTE: Don't reset color_tint in game - let other systems (FREEZE, etc.) control it

	if (current_state == GameState::IN_GAME && previous_state != GameState::IN_GAME) {
		restart_game();
	} else if (current_state == GameState::TUTORIAL_IN_PROGRESS && previous_state != GameState::TUTORIAL_IN_PROGRESS) {
		initialize_tutorial();
	}
	previous_state = current_state;
	
	// Handle state-specific updates
	if (is_in_game()) {
		update_sniper_aiming_mode(elapsed_ms_since_last_update);
		
		// Apply time scaling for slow motion effect
		float time_scale = get_time_scale();
		float scaled_elapsed_ms = elapsed_ms_since_last_update * time_scale;
		
		// Update AI system
		ai_system->update_decision(scaled_elapsed_ms, player);
		
		// Update player movement
		movement_system->update_player_movement(player, input_system, elapsed_ms_since_last_update,
		                                        window_width_px, window_height_px);

		bool is_frozen = freeze_timer > 0.f;
		debugging.in_freeze_mode = is_frozen;

		if (is_frozen) {
			freeze_timer -= elapsed_ms_since_last_update;

			// Flash effect
			if (freeze_timer > FREEZE_DURATION_MS - FREEZE_FLASH_DURATION_MS) {
				float t = (FREEZE_DURATION_MS - freeze_timer) / FREEZE_FLASH_DURATION_MS; // 0 -> 1
				vec3 white = { 5.0f, 5.0f, 5.0f };
				vec3 ice_blue = { 0.5f, 0.8f, 1.0f };
				if (!registry.screenStates.components.empty()) {
					registry.screenStates.components[0].color_tint = white * (1.f - t) + ice_blue * t;
				}
			}
			else {
				if (!registry.screenStates.components.empty()) {
					registry.screenStates.components[0].color_tint = { 0.5f, 0.8f, 1.0f };
				}
			}

			// Countdown audio
			static bool played_2s = false;
			static bool played_1s = false;

			// Reset flags if timer just started
			if (freeze_timer > FREEZE_DURATION_MS - 100.f) {
				played_2s = false;
				played_1s = false;
			}

			if (freeze_timer <= 2000.f && freeze_timer > 1000.f && !played_2s) {
				audio_system->play_sound("count_down");
				played_2s = true;
			}
			if (freeze_timer <= 1000.f && freeze_timer > 0.f && !played_1s) {
				audio_system->play_sound("count_down");
				played_1s = true;
			}

			// Update HUD timer
			hud_system->update_freeze_timer(freeze_timer);

			if (freeze_timer <= 0.f) {
				// Time's up
				freeze_timer = 0.f;
				audio_system->play_sound("times_up");

				// Restore screen color
				if (!registry.screenStates.components.empty()) {
					registry.screenStates.components[0].color_tint = { 1.f, 1.f, 1.f };
				}

				hud_system->remove_freeze_timer();
				played_2s = false;
				played_1s = false;
			}
		}
		update_gunpoint_powerups(elapsed_ms_since_last_update);

		// Update enemy movement (use scaled time for slow motion)
		if (!is_frozen) {
			movement_system->update_enemies_movement(scaled_elapsed_ms);
		}

		// Update shooting systems
		vec2 mouse_pos = input_system->get_mouse_position();
		bool mouse_held = input_system->is_mouse_button_held(GLFW_MOUSE_BUTTON_LEFT);
		
		// Player shooting uses sniper spread when in sniper mode
		float shooting_spread = GameConfig::PLAYER_SHOOT_SPREAD_DEG;
		if (registry.sniperAimingModes.has(player)) {
			SniperAimingMode& sniper = registry.sniperAimingModes.get(player);
			if (sniper.active) {
				shooting_spread = GameConfig::SniperMode::SPREAD_ANGLE_DEG;
			}
		}
		shooting_system->update_player_shooting(elapsed_ms_since_last_update, player, mouse_pos,
		                                        mouse_held, renderer, audio_system, shooting_spread);
		
		if (!is_frozen) {
			shooting_system->update_enemy_shooting(scaled_elapsed_ms, player, renderer);
		}
		damage_skin_system->update(scaled_elapsed_ms);
		
		// Update attachment EARLY: before cleanup to ensure proper parent-child handling
		attach_system->update_attachment(elapsed_ms_since_last_update);

		// Remove debug info from the last step
		while (registry.debugComponents.entities.size() > 0)
		    registry.remove_all_components_of(registry.debugComponents.entities.back());

		// Visualize mesh bounding boxes in debug mode
		if (debugging.in_debug_mode) {
		for (Entity entity : registry.meshBoundingBoxes.entities) {
			if (registry.motions.has(entity)) {
				Motion& motion = registry.motions.get(entity);
				MeshBoundingBox& bbox = registry.meshBoundingBoxes.get(entity);
				
				// Draw AABB rectangle if has one
				if (registry.aabb.has(entity)) {
					AxisAlignedBoundingBox& aabb = registry.aabb.get(entity);
					drawAABB(aabb.min, aabb.max, vec3(1.f, 1.f, 0.f)); // Yellow
				}
				
				// Create transformation matrix
				Transform transform;
				transform.mat = { { 1.f, 0.f, 0.f }, { 0.f, 1.f, 0.f }, { 0.f, 0.f, 1.f } };
				transform.translate(motion.position);
				transform.rotate(motion.angle);
				transform.scale(motion.scale);
				
			// Draw each edge of the mesh bounding box
			for (const Edge& edge : bbox.edges) {
				// Transform edge vertices to world space
				vec3 v0_local = vec3(edge.vertices.first, 1.f);
				vec3 v1_local = vec3(edge.vertices.second, 1.f);
				vec3 v0_world = transform.mat * v0_local;
				vec3 v1_world = transform.mat * v1_local;
								
				// Calculate line position, angle and scale
					vec2 line_start = vec2(v0_world.x, v0_world.y);
					vec2 line_end = vec2(v1_world.x, v1_world.y);
					vec2 line_center = (line_start + line_end) / 2.f;
					vec2 line_vector = line_end - line_start;
					float line_length = glm::length(line_vector);
					float line_angle = atan2(line_vector.y, line_vector.x);
					
					// Create debug line entity
					Entity line_entity = createLine(line_center, vec2(line_length, 3.f), vec3(1.f, 0.f, 0.f));	 // Red
					if (registry.motions.has(line_entity)) {
						registry.motions.get(line_entity).angle = line_angle;
					}
				}
			}
		}
	}

		// Cleanup off-screen entities
		cleanup_system->remove_offscreen_entities(window_width_px, window_height_px);

		cleanup_system->remove_slow_shells();

		current_speed = attribute_system->update_spawn_rate(score_system);

		// Spawn entities
		if (freeze_timer <= 0.f) {
			spawning_system->update_spawning(elapsed_ms_since_last_update, renderer, current_speed,
				window_width_px, window_height_px);
		}

		// Process death timers and check for game restart
		if (cleanup_system->process_death_timers(elapsed_ms_since_last_update, audio_system)) 
		{
			while (!registry.motions.entities.empty())
				registry.remove_all_components_of(registry.motions.entities.back());

			if (!registry.screenStates.components.empty()) {
				ScreenState& screen = registry.screenStates.components[0];
				screen.darken_screen_factor = 0;
			}

			// Check and update high score
			this->score_system->check_and_update_high_score();

			// Switch back to menu music on game over
			audio_system->switch_music("menu", 1500);  // 1.5 second fade to menu music

			this->menu_system->switchToState(GameState::PAUSED);
			this->menu_system->createGameOverMenu(this->score_system->get_score());

			//restart_game();
			return true;
		}

		cleanup_system->update_destroy_on_anim_end(); 

		cleanup_system->update_hit_flashes(elapsed_ms_since_last_update);
		// Update invincibility timers
		cleanup_system->update_invincible(elapsed_ms_since_last_update);

		// Update and remove expired light-up effects
		cleanup_system->update_lightup_effects(elapsed_ms_since_last_update);

		// Update flicker effects
		flicker_system->update_flicker(elapsed_ms_since_last_update);

		// Update animation
		if (!is_frozen) {
			animation_system->update_animation(elapsed_ms_since_last_update);
			renderer->update_time(elapsed_ms_since_last_update);
		}

		// Update health bar
		health_bar_system->update(elapsed_ms_since_last_update);

		if (!is_frozen) {
			black_hole_system->update(elapsed_ms_since_last_update);
		}

	} else if (is_in_tutorial()) {
		// Handle tutorial-specific updates
		update_sniper_aiming_mode(elapsed_ms_since_last_update);
		update_tutorial_systems(elapsed_ms_since_last_update);
	}

	if (!is_in_game()) {
		renderer->update_time(elapsed_ms_since_last_update);
	}
	particle_system->update(elapsed_ms_since_last_update);

	// Handle FPS display toggle
	auto key_states = input_system->get_movement_keys();
	static bool prev_toggle_fps = false;
	if (key_states.toggle_fps_display && !prev_toggle_fps) {
		hud_system->toggle_fps_display();
	}
	prev_toggle_fps = key_states.toggle_fps_display;

	// Update HUD
	hud_system->update(elapsed_ms_since_last_update, player, score_system);
	return true;
}

// Reset the world state to its initial state
void WorldSystem::restart_game() {
	// Switch to battle music
	audio_system->switch_music("battle", 1000);
	// Reset score
	score_system->reset_score();

	// Reset freeze timer and mode
	freeze_timer = 0.f;
	debugging.in_freeze_mode = false;
	if (!registry.screenStates.components.empty()) {
		registry.screenStates.components[0].color_tint = { 1.f, 1.f, 1.f };
	}

	// Reset sniper aiming mode
	audio_system->set_slow_motion_mode(false);

	// Reset BOSS cycle
	spawning_system->reset_boss_cycle();

	// Debugging for memory/component leaks
	registry.list_all_components();
	printf("Restarting\n");

	// Reset the game speed
	current_speed = attribute_system->update_spawn_rate(score_system);
	// Clear all existing gameplay entities
	clear_gameplay_entities();

	// Debugging for memory/component leaks
	registry.list_all_components();


	// create background again
	createBackground(renderer, { window_width_px / 2.f, window_height_px / 2.f },
		TEXTURE_ASSET_ID::BACKGROUND_1, -0.01f);
	createBackground(renderer, { window_width_px / 2.f, window_height_px / 2.f },
		TEXTURE_ASSET_ID::DARKSTARTS, -0.02f); // Layer 1 Slow speed 
	createBackground(renderer, { window_width_px / 2.f, window_height_px / 2.f },
		TEXTURE_ASSET_ID::PLANTS, -0.05f); // Layer 2 Middle speed

	// Log scrolling background only once
	static bool scrolling_background_logged = false;
	if (!scrolling_background_logged) {
		printf("[ScrollingBackground] -> Active.\n");
		scrolling_background_logged = true;
	}

	// create a new Player
	player = createPlayer(renderer, { window_width_px * 0.5f, window_height_px * 0.85f});
	registry.colors.insert(player, PLAYER_ALIVE_COLOR);
	
	// create a flame that will attach on player
	Entity flame = createFlame(renderer, player);
	Entity drift_emitter = createParticleEmitter(renderer, player, ParticleEmitterPreset::DriftThruster,
		vec2({ -GameConfig::PLAYER_1_WIDTH * 0.7f, 0.f }));
	if (registry.players.has(player)) {
		registry.players.get(player).drift_emitter = drift_emitter;
	}
	

	// restore player drag_coef
	if (registry.motions.has(player)) {
		Motion& motion = registry.motions.get(player);
		motion.drag_coef = player_drag_coef;
	}

	// Add gun point component directly to the player
	GunPoint& player_gunPoint = registry.gunPoints.emplace(player);
	player_gunPoint.position = PLAYER_GUNPOINT_OFFSET;
	player_gunPoint.angle = 0.f;

	// Initialize HUD
	hud_system->initialize_hud(renderer, player, score_system);
}

void WorldSystem::clear_gameplay_entities() {
	// remove all entities 
	// First, ensure menu entities are cleared to prevent menu backgrounds from interfering
	menu_system->clearMenuEntities();
	while (!registry.motions.entities.empty()) {
	    registry.remove_all_components_of(registry.motions.entities.back());
	}

	// clear transient gameplay-only containers that might not own a Motion component
	registry.collisions.clear();
	registry.damageEvents.clear();
	registry.damagePopups.clear();

	player = Entity();
}
void WorldSystem::update_gunpoint_powerups(float elapsed_ms) {
	float player_min_remaining = std::numeric_limits<float>::max();
	bool player_slot_active = false;

	for (uint i = 0; i < registry.gunPoints.components.size(); ++i) {
		Entity entity = registry.gunPoints.entities[i];
		GunPoint& gunPoint = registry.gunPoints.components[i];
		auto& extras = gunPoint.additional_offsets;
		if (extras.empty())
			continue;
		for (auto& slot : extras) {
			slot.remaining_ms -= elapsed_ms;
		}
		extras.erase(std::remove_if(extras.begin(), extras.end(), [](const GunPointSlot& slot) {
			return slot.remaining_ms <= 0.f;
		}), extras.end());

		if (entity == player && !extras.empty()) {
			for (const auto& slot : extras) {
				if (slot.remaining_ms > 0.f) {
					player_slot_active = true;
					player_min_remaining = std::min(player_min_remaining, slot.remaining_ms);
				}
			}
		}
	}

    auto clear_shell_flicker = [&]() {
        for (uint si = 0; si < registry.shells.entities.size(); ++si) {
            Entity shell_entity = registry.shells.entities[si];
            Shell& shell = registry.shells.components[si];
            if (shell.owner == player && registry.flickerOpacities.has(shell_entity)) {
                registry.flickerOpacities.remove(shell_entity);
            }
        }
    };

    if (!registry.players.has(player) || !player_slot_active) {
        clear_shell_flicker();
        return;
    }

    if (player_min_remaining <= GameConfig::GUNPOINT_FLICKER_WARNING_MS) {
        float clamped = std::max(0.f, player_min_remaining);
        float ratio = GameConfig::GUNPOINT_FLICKER_WARNING_MS > 0.f
            ? (clamped / GameConfig::GUNPOINT_FLICKER_WARNING_MS)
            : 0.f;
        ratio = std::max(0.f, std::min(1.f, ratio));
		float period = GameConfig::GUNPOINT_FLICKER_MIN_PERIOD_MS +
			(GameConfig::GUNPOINT_FLICKER_MAX_PERIOD_MS - GameConfig::GUNPOINT_FLICKER_MIN_PERIOD_MS) * ratio;

        for (uint si = 0; si < registry.shells.entities.size(); ++si) {
            Entity shell_entity = registry.shells.entities[si];
            Shell& shell = registry.shells.components[si];
            if (shell.owner != player)
                continue;

            FlickerOpacity& flicker = registry.flickerOpacities.has(shell_entity)
                ? registry.flickerOpacities.get(shell_entity)
                : registry.flickerOpacities.emplace(shell_entity);
            flicker.enabled = true;
            flicker.minimum_alpha = GameConfig::GUNPOINT_FLICKER_MIN_ALPHA;
            flicker.maximum_alpha = 1.0f;
            flicker.period_ms = std::max(GameConfig::GUNPOINT_FLICKER_MIN_PERIOD_MS, period);
        }
    }
    else {
        clear_shell_flicker();
    }
}

void WorldSystem::exit_to_main_menu() {
	if (!is_in_game())
		return;
	// Return to menu music when leaving gameplay
	audio_system->switch_music("menu", 1000);
	// Ensure the menu renders at full brightness (death fade can leave it dim)
	if (!registry.screenStates.components.empty()) {
		registry.screenStates.components[0].darken_screen_factor = 0.f;
		// Reset screen tint from freeze effect
		registry.screenStates.components[0].color_tint = { 1.f, 1.f, 1.f };
	}

	// Reset freeze timer and mode
	freeze_timer = 0.f;
	debugging.in_freeze_mode = false;

	// Reset sniper aiming mode
	audio_system->set_slow_motion_mode(false);

	// stop showing in-game HUD elements
	if (hud_system)
		hud_system->clear_all();
	if (input_system)
		input_system->clear_all_keys();

	// Remove everything the renderer might still draw from gameplay
	clear_gameplay_entities();

	menu_system->switchToState(GameState::MAIN_MENU);
}

// Compute collisions between entities
void WorldSystem::handle_collisions() {
	// Handle damage collisions
	damage_system->handle_damage_collisions(audio_system, score_system);

	// Handle tutorial-specific collisions if in tutorial mode
	if (is_in_tutorial()) {
		handle_tutorial_collisions();
	}

	// Other collisions
	auto& collisionsRegistry = registry.collisions;

	auto grant_gunpoints = [&](Entity target) {
		if (!registry.gunPoints.has(target))
			return;
		GunPoint& gunPoint = registry.gunPoints.get(target);
		auto& extras = gunPoint.additional_offsets;
		extras.erase(std::remove_if(extras.begin(), extras.end(), [](const GunPointSlot& slot) {
			return slot.remaining_ms <= 0.f;
		}), extras.end());

		const float duration = GameConfig::GUNPOINT_POWERUP_DURATION_MS;
		int activated = 0;
		for (size_t idx = 0; idx < GameConfig::PLAYER_EXTRA_GUNPOINT_OFFSETS.size(); ++idx) {
			auto it = std::find_if(extras.begin(), extras.end(), [idx](const GunPointSlot& slot) {
				return slot.config_index == idx;
			});
			if (it == extras.end()) {
				if (extras.size() >= GameConfig::PLAYER_EXTRA_GUNPOINT_OFFSETS.size())
					break;
				GunPointSlot slot;
				slot.offset = GameConfig::PLAYER_EXTRA_GUNPOINT_OFFSETS[idx];
				slot.remaining_ms = duration;
				slot.config_index = idx;
				extras.push_back(slot);
			}
			else {
				it->remaining_ms = duration;
			}
			activated++;
			if (activated >= GameConfig::PLAYER_GUNPOINTS_PER_POWERUP)
				break;
		}
		size_t active = 1 + extras.size();
		printf("[PowerUp] Gunpoints active %zu (%.1fs)\n", active, duration / 1000.f);
	};
	for (uint i = 0; i < collisionsRegistry.components.size(); i++) {
		Entity entity = collisionsRegistry.entities[i];
		Entity entity_other = collisionsRegistry.components[i].other;

		// Handle Player - Eatable collisions
		// Check both directions since collision is only added once
		if (registry.players.has(entity) && registry.eatables.has(entity_other)) {
			if (!registry.deathTimers.has(entity)) {
				// powerUP, eat sound, award point, set the LightUp timer
				if (registry.powerUps.has(entity_other)) {
					PowerUp& pu = registry.powerUps.get(entity_other);

					if (pu.type == PowerUpType::HEALTH_UP) {
						if (registry.survivables.has(entity)) {
							Survivable& surv = registry.survivables.get(entity);
							float old_health = surv.health;
							float new_health = surv.health + FISH_HEAL_AMOUNT;
							if (new_health > surv.max_health) {
								surv.max_health += FISH_INCREMENT_MAX_HP;
								surv.health = surv.max_health;
							} else {
								surv.health = new_health;
							}
							int heal_amount = (int)std::max(0.f, surv.health - old_health);
							if (heal_amount > 0) {
								Entity ev; DamageEvent& de = registry.damageEvents.emplace(ev);
								if (registry.motions.has(entity)) { 
									de.position = registry.motions.get(entity).position;
								}
								de.amount = -heal_amount;
							}
							printf("[PowerUp] Player healed +%d HP (%.1f / %.1f)\n",
								FISH_HEAL_AMOUNT, surv.health, surv.max_health);
						}
					}
					else if (pu.type == PowerUpType::DAMAGE_UP) {
						if (registry.players.has(entity)) {
							Player& player_comp = registry.players.get(entity);
							player_comp.damage_factor *= 1.2f;
							printf("[PowerUp] Player damage boosted * 1.2\n");
						}
					}
					else if (pu.type == PowerUpType::SHIELD) {
						Entity player_entity = entity; 

						Entity existing_shield = Entity();
						for (uint j = 0; j < registry.shields.size(); ++j) {
							if (registry.shields.components[j].owner == player_entity) {
								existing_shield = registry.shields.entities[j];
								break;
							}
						}

						if (existing_shield != Entity() && registry.survivables.has(existing_shield)) {
							Survivable& surv = registry.survivables.get(existing_shield);
							surv.max_health = GameConfig::PLAYER_SHIELD_CAPACITY;
							surv.health = GameConfig::PLAYER_SHIELD_CAPACITY;
						}
						else {
							createShield(renderer, player_entity);
						}

						audio_system->play_sound("shield_enable");
						printf("[PowerUp] Shield up! (%.1f HP)\n", GameConfig::PLAYER_SHIELD_CAPACITY);
					}

					else if (pu.type == PowerUpType::NUKE) {
						std::vector<Entity> enemies_to_remove = registry.deadlys.entities;
						for (Entity e : enemies_to_remove) {
							registry.remove_all_components_of(e);
						}
						printf("[PowerUp] NUKE activated! All enemies destroyed.\n");
					}
					else if (pu.type == PowerUpType::FREEZE) {
						freeze_timer = FREEZE_DURATION_MS;
						audio_system->play_sound("time_freeze");
					
					// Remove all shells whose owner is not the Player
					for (int shell_index = registry.shells.entities.size() - 1; shell_index >= 0; shell_index--) {
						Entity shell_entity = registry.shells.entities[shell_index];
						Shell& shell = registry.shells.components[shell_index];
							if (shell.owner != player) {
								registry.remove_all_components_of(shell_entity);
							}
						}

						// Screen color change
						if (!registry.screenStates.components.empty()) {
							registry.screenStates.components[0].color_tint = { 0.5f, 0.8f, 1.0f }; // Ice blue
						}
						
					printf("[PowerUp] FREEZE activated!\n");
				}
				else if (pu.type == PowerUpType::GUNPOINT) {
					grant_gunpoints(entity);
				}
			}

				registry.remove_all_components_of(entity_other);
				audio_system->play_sound("eat");
				score_system->add_points(1);

				if (registry.lightUps.has(entity)) {
					registry.lightUps.get(entity).counter_ms = LIGHTUP_DURATION_MS;
				}
				else {
					LightUp& glow = registry.lightUps.emplace(entity);
					glow.counter_ms = LIGHTUP_DURATION_MS;
				}
			}
		}
		// Check reverse direction: eatable entity vs player
		else if (registry.eatables.has(entity) && registry.players.has(entity_other)) {
			if (!registry.deathTimers.has(entity_other)) {

				// PowerUP eat sound, award point, set the LightUp timer
				if (registry.powerUps.has(entity)) {
					PowerUp& pu = registry.powerUps.get(entity);

					if (pu.type == PowerUpType::HEALTH_UP) {
						if (registry.survivables.has(entity_other)) {
							Survivable& surv = registry.survivables.get(entity_other);
							float old_health = surv.health;
							float new_health = surv.health + FISH_HEAL_AMOUNT;
							if (new_health > surv.max_health) {
								surv.max_health += FISH_INCREMENT_MAX_HP;
								surv.health = surv.max_health;
							} else {
								surv.health = new_health;
							}
							int heal_amount = (int)std::max(0.f, surv.health - old_health);
							if (heal_amount > 0) {
								Entity ev; DamageEvent& de = registry.damageEvents.emplace(ev);
								if (registry.motions.has(entity_other)) {
									de.position = registry.motions.get(entity_other).position;
								}
								de.amount = -heal_amount;
							}
							printf("[PowerUp] Player healed +%d HP (%.1f / %.1f)\n", heal_amount, surv.health, surv.max_health);
						}
					}
					else if (pu.type == PowerUpType::DAMAGE_UP) {
						if (registry.players.has(entity_other)) {
							Player& player_comp = registry.players.get(entity_other);
							player_comp.damage_factor *= 1.2f;
							printf("[PowerUp] Player damage boosted * 1.2\n");
						}
					}
					else if (pu.type == PowerUpType::SHIELD) {
						Entity player_entity = entity_other;

						Entity existing_shield = Entity();
						for (uint j = 0; j < registry.shields.size(); ++j) {
							if (registry.shields.components[j].owner == player_entity) {
								existing_shield = registry.shields.entities[j];
								break;
							}
						}

						if (existing_shield != Entity() && registry.survivables.has(existing_shield)) {
							Survivable& surv = registry.survivables.get(existing_shield);
							surv.max_health = GameConfig::PLAYER_SHIELD_CAPACITY;
							surv.health = GameConfig::PLAYER_SHIELD_CAPACITY;
						}
						else {
							createShield(renderer, player_entity);
						}

						audio_system->play_sound("shield_enable");
						printf("[PowerUp] Shield up! (%.1f HP)\n", GameConfig::PLAYER_SHIELD_CAPACITY);
					}

					else if (pu.type == PowerUpType::NUKE) {
						std::vector<Entity> enemies_to_remove = registry.deadlys.entities;
						for (Entity e : enemies_to_remove) {
							registry.remove_all_components_of(e);
						}
						printf("[PowerUp] NUKE activated! All enemies destroyed.\n");
					}
					else if (pu.type == PowerUpType::FREEZE) {
						freeze_timer = FREEZE_DURATION_MS;
						audio_system->play_sound("time_freeze");

					// Remove all shells whose owner is not the Player
					for (int shell_index = registry.shells.entities.size() - 1; shell_index >= 0; shell_index--) {
						Entity shell_entity = registry.shells.entities[shell_index];
						Shell& shell = registry.shells.components[shell_index];
							if (shell.owner != player) {
								registry.remove_all_components_of(shell_entity);
							}
						}

						// Screen color change
						if (!registry.screenStates.components.empty()) {
							registry.screenStates.components[0].color_tint = { 5.0f, 5.0f, 5.0f }; // Flash white
						}

					printf("[PowerUp] FREEZE activated!\n");
				}
				else if (pu.type == PowerUpType::GUNPOINT) {
					grant_gunpoints(entity_other);
				}
			}
			}

				registry.remove_all_components_of(entity);
				audio_system->play_sound("eat");
				score_system->add_points(1);

				if (registry.lightUps.has(entity_other)) {
					registry.lightUps.get(entity_other).counter_ms = LIGHTUP_DURATION_MS;
				}
				else {
					LightUp& glow = registry.lightUps.emplace(entity_other);
					glow.counter_ms = LIGHTUP_DURATION_MS;
				}
			}
		}
	

	// Remove all collisions from this simulation step
	registry.collisions.clear();
}

// Should the game be over ?
bool WorldSystem::is_over() const {
	return bool(glfwWindowShouldClose(window)) || quit_requested;
}

// Request clean exit from the game
void WorldSystem::request_quit() {
	// Clear all gameplay entities first
	clear_gameplay_entities();
	// Clear menu entities
	if (menu_system) {
		menu_system->clearMenuEntities();
	}
	// Set flag to exit from main game loop
	quit_requested = true;
}

// On key callback
void WorldSystem::on_key(int key, int, int action, int mod) {
	// key is of 'type' GLFW_KEY_
	// action can be GLFW_PRESS GLFW_RELEASE GLFW_REPEAT

	// Handle tutorial input
	if (is_in_tutorial()) {
		handle_tutorial_input(key, action, mod);
		return;
	}

	// Handle menu input
	if (!is_in_game()) {
		menu_system->onKey(key, action, mod);
		return;
	}

	// Handle in-game input
	input_system->handle_keyboard(key, action, mod);

	if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
		exit_to_main_menu();
		return;
	}

	// Resetting game
	if (action == GLFW_RELEASE && key == GLFW_KEY_R) {
		int w, h;
		glfwGetWindowSize(window, &w, &h);

        restart_game();
	}

	// Debugging - toggle with backslash key
	if (key == GLFW_KEY_BACKSLASH && action == GLFW_PRESS) {
		debugging.in_debug_mode = !debugging.in_debug_mode;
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

	// Shell switching for player
	if (action == GLFW_PRESS && registry.players.has(player)) {
		ShellType new_shell_type = ShellType::AP;
		bool shell_changed = false;
		
		if (key == GLFW_KEY_1) {
			// Switch to AP
			new_shell_type = ShellType::AP;
			Weapon ap_weapon = WeaponPrototypes::create_weapon(new_shell_type);
			if (registry.weapons.has(player)) {
				registry.weapons.get(player) = ap_weapon;
			} else {
				registry.weapons.emplace(player, ap_weapon);
			}
			printf("Switched to AP shells\n");
			shell_changed = true;
		}
		else if (key == GLFW_KEY_2) {
			// Switch to HE
			new_shell_type = ShellType::HE;
			Weapon he_weapon = WeaponPrototypes::create_weapon(new_shell_type);
			if (registry.weapons.has(player)) {
				registry.weapons.get(player) = he_weapon;
			} else {
				registry.weapons.emplace(player, he_weapon);
			}
			printf("Switched to HE shells\n");
			shell_changed = true;
		}
		else if (key == GLFW_KEY_3) {
			// Switch to Bullet
			new_shell_type = ShellType::Bullet;
			Weapon bullet_weapon = WeaponPrototypes::create_weapon(new_shell_type);
			if (registry.weapons.has(player)) {
				registry.weapons.get(player) = bullet_weapon;
			} else {
				registry.weapons.emplace(player, bullet_weapon);
			}
			printf("Switched to Bullet shells\n");
			shell_changed = true;
		}
		
		if (shell_changed) {
			if (registry.weapons.has(player)) {
				cache_sniper_weapon_stats(registry.weapons.get(player));
			}
			hud_system->update_shell_type_display(new_shell_type);
			// Exit sniper mode if switching away from HE
			if (new_shell_type != GameConfig::SniperMode::REQUIRED_SHELL_TYPE) {
				if (registry.sniperAimingModes.has(player)) {
					exit_sniper_mode();
				}
			}
		}
	}
	// Toggle permanent invincibility for player (for debugging)
	if (key == GLFW_KEY_I && action == GLFW_PRESS && registry.players.has(player)) {
	
		if (!registry.invincibles.has(player))
			registry.invincibles.emplace(player);

		Invincible& inv = registry.invincibles.get(player);


		inv.permanent = !inv.permanent;
		inv.enabled = inv.permanent;
		inv.timer_ms = 0.f; // reset timer so shader color always starts from same phase
		if (inv.permanent) {
			printf("[DEBUG] Permanent Invincible Mode ON\n");
		}
		else {
			printf("[DEBUG] Permanent Invincible Mode OFF\n");
		}
	}

}

void WorldSystem::on_mouse_move(vec2 mouse_position) {
	// Always update menu system for button hover effects
	menu_system->onMouseMove(mouse_position);

	// Update input system if in game or tutorial
	if (is_in_game() || is_in_tutorial()) {
		input_system->handle_mouse_move(mouse_position);
	}
}

void WorldSystem::on_mouse_button(int button, int action, int mods) {
	if (is_in_game() || is_in_tutorial()) {
		input_system->handle_mouse_button(button, action, mods);
		
		bool allow_sniper_input = is_in_game() || (is_in_tutorial() && tutorial_system->isSniperStepActive());
		if (allow_sniper_input && button == GLFW_MOUSE_BUTTON_RIGHT) {
			Entity sniper_player = get_sniper_player_entity();
			if (action == GLFW_PRESS) {
				// Check if player has HE shells equipped
				if (registry.players.has(sniper_player) && registry.weapons.has(sniper_player)) {
					Weapon& weapon = registry.weapons.get(sniper_player);
					if (weapon.shell_proto.type == GameConfig::SniperMode::REQUIRED_SHELL_TYPE) {
						enter_sniper_mode();
					}
				}
			}
			else if (action == GLFW_RELEASE) {
				// Exit sniper mode when right mouse button is released
				if (registry.sniperAimingModes.has(sniper_player)) {
					exit_sniper_mode();
				}
			}
		}
	} else {
		menu_system->onMouseButton(button, action, mods);
	}
}

void WorldSystem::on_mouse_scroll(double xoffset, double yoffset) {
	if (is_in_tutorial()) {
		tutorial_system->handle_scroll_input(yoffset, hud_system);
		return;
	}

	// Only handle scroll in main game
	if (!is_in_game()) {
		return;
	}

	// Only switch shells for player entity
	if (!registry.players.has(player)) {
		return;
	}

	// Get current shell type
	ShellType current_shell_type = ShellType::AP;
	if (registry.weapons.has(player)) {
		current_shell_type = registry.weapons.get(player).shell_proto.type;
	}

	// Determine new shell type based on scroll direction
	ShellType new_shell_type = current_shell_type;
	
	if (yoffset < 0) {
		// Scroll down -> next shell type (AP -> HE -> Bullet -> AP)
		switch (current_shell_type) {
			case ShellType::AP:
				new_shell_type = ShellType::HE;
				break;
			case ShellType::HE:
				new_shell_type = ShellType::Bullet;
				break;
			case ShellType::Bullet:
				new_shell_type = ShellType::AP;
				break;
		}
	} else if (yoffset > 0) {
		// Scroll up -> previous shell type (AP -> Bullet -> HE -> AP)
		switch (current_shell_type) {
			case ShellType::AP:
				new_shell_type = ShellType::Bullet;
				break;
			case ShellType::HE:
				new_shell_type = ShellType::AP;
				break;
			case ShellType::Bullet:
				new_shell_type = ShellType::HE;
				break;
		}
	}

	// Apply the new shell type if it changed
	if (new_shell_type != current_shell_type) {
		Weapon new_weapon = WeaponPrototypes::create_weapon(new_shell_type);
		if (registry.weapons.has(player)) {
			registry.weapons.get(player) = new_weapon;
		} else {
			registry.weapons.emplace(player, new_weapon);
		}
		cache_sniper_weapon_stats(registry.weapons.get(player));

		// Update HUD display
		hud_system->update_shell_type_display(new_shell_type);

		// Print confirmation message
		const char* shell_name = "";
		switch (new_shell_type) {
			case ShellType::AP:
				shell_name = "AP";
				break;
			case ShellType::HE:
				shell_name = "HE";
				break;
			case ShellType::Bullet:
				shell_name = "Bullet";
				break;
		}
		printf("Switched to %s shells\n", shell_name);
		
		// Exit sniper mode if switching away from HE
		if (new_shell_type != GameConfig::SniperMode::REQUIRED_SHELL_TYPE) {
			if (registry.sniperAimingModes.has(player)) {
				exit_sniper_mode();
			}
		}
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

// Helper
bool WorldSystem::is_in_tutorial() const {
	return menu_system->getCurrentState() == GameState::TUTORIAL_IN_PROGRESS;
}

// Helper
bool WorldSystem::is_in_game() const {
	return menu_system->getCurrentState() == GameState::IN_GAME;
}

// Update tutorial-specific logic
void WorldSystem::update_tutorial_step(float elapsed_ms) {
	// Update tutorial system
	tutorial_system->step(elapsed_ms);

	// Find player entity in tutorial
	for (Entity player_entity : registry.players.entities) {
		// Update player movement
		movement_system->update_player_movement(player_entity, input_system, elapsed_ms,window_width_px, window_height_px);

		// Update player shooting
		vec2 mouse_pos = input_system->get_mouse_position();
		bool mouse_held = input_system->is_mouse_button_held(GLFW_MOUSE_BUTTON_LEFT);
		float shooting_spread = GameConfig::PLAYER_SHOOT_SPREAD_DEG;
		if (registry.sniperAimingModes.has(player_entity)) {
			SniperAimingMode& sniper = registry.sniperAimingModes.get(player_entity);
			if (sniper.active) {
				shooting_spread = GameConfig::SniperMode::SPREAD_ANGLE_DEG;
			}
		}

		bool tutorial_sniper_step = tutorial_system != nullptr && tutorial_system->isSniperStepActive();
		if (!tutorial_sniper_step && registry.sniperAimingModes.has(player_entity)) {
			exit_sniper_mode_for(player_entity);
		}
		shooting_system->update_player_shooting(elapsed_ms, player_entity, mouse_pos,mouse_held, renderer, audio_system, shooting_spread);

		// Update enemy shooting (tutorial may have enemies)
		shooting_system->update_enemy_shooting(elapsed_ms, player_entity, renderer);
		break; // Only one player
	}

	// Update enemy movement
	movement_system->update_enemies_movement(elapsed_ms);

	// Update collisions
	handle_collisions();

	// Cleanup off-screen entities
	cleanup_system->remove_offscreen_entities(window_width_px, window_height_px);

	// Update visual effects
	damage_skin_system->update(elapsed_ms);
	cleanup_system->update_lightup_effects(elapsed_ms);
	cleanup_system->update_hit_flashes(elapsed_ms);
	cleanup_system->update_invincible(elapsed_ms);
	flicker_system->update_flicker(elapsed_ms);
	attach_system->update_attachment(elapsed_ms);
	animation_system->update_animation(elapsed_ms);
}

// Handle tutorial-specific collision logic
void WorldSystem::handle_tutorial_collisions() {
	for (Entity entity : registry.tutorialTargets.entities) {
		if (registry.survivables.has(entity)) {
			Survivable& survivable = registry.survivables.get(entity);
			TutorialTarget& target = registry.tutorialTargets.get(entity);

			// Check if target is destroyed
			if (survivable.health <= 0.f && !target.is_destroyed) {
				target.is_destroyed = true;

				tutorial_system->onTutorialTargetDestroyed(entity);

				registry.remove_all_components_of(entity);
			}
		}
	}
}

// ============================================
// Tutorial Separation Functions
// ============================================

void WorldSystem::initialize_tutorial() {
	// Clear all shells before starting tutorial
	while (!registry.shells.entities.empty()) {
		Entity shell_entity = registry.shells.entities.back();
		if (registry.shells.has(shell_entity)) {
			registry.remove_all_components_of(shell_entity);
		} else {
			registry.shells.entities.pop_back();
		}
	}
	
	// Start tutorial system
	tutorial_system->startTutorial();

	// Initialize HUD for tutorial
	Entity tutorial_player = Entity();
	if (!registry.players.entities.empty()) {
		tutorial_player = registry.players.entities[0];
	}

	hud_system->initialize_icon(renderer, tutorial_player, score_system);

	// Set initial shell type display
	ShellType default_type = ShellType::AP;
	if (registry.weapons.has(tutorial_player)) {
		default_type = registry.weapons.get(tutorial_player).shell_proto.type;
	}
	hud_system->update_shell_type_display(default_type);
}

void WorldSystem::handle_tutorial_input(int key, int action, int mod) {
	if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
		tutorial_system->endTutorial();
		hud_system->clear_all();
		
		// Clear all shells before switching to menu
		while (!registry.shells.entities.empty()) {
			Entity shell_entity = registry.shells.entities.back();
			if (registry.shells.has(shell_entity)) {
				registry.remove_all_components_of(shell_entity);
			} else {
				registry.shells.entities.pop_back();
			}
		}
		
		menu_system->switchToState(GameState::MAIN_MENU);
		return;
	}

	// Disable player input during step transition
	if (registry.tutorialStates.entities.size() > 0) {
		TutorialState& tutorial_state = registry.tutorialStates.get(registry.tutorialStates.entities[0]);
		if (tutorial_state.in_step_transition) {
			return;  // Skip all input processing during transition
		}
	}

	input_system->handle_keyboard(key, action, mod);
	
	// Let tutorial system handle shell switching
	tutorial_system->handle_key_input(key, action, hud_system);
}

void WorldSystem::update_tutorial_systems(float elapsed_ms) {
	// Update tutorial step logic
	update_tutorial_step(elapsed_ms);
	
	// Check if transition just finished and clear input states to prevent momentum carryover
	if (registry.tutorialStates.entities.size() > 0) {
		TutorialState& tutorial_state = registry.tutorialStates.get(registry.tutorialStates.entities[0]);
		if (tutorial_state.transition_just_completed) {
			input_system->clear_all_keys();
			tutorial_state.transition_just_completed = false;  // Reset flag
		}
	}
	
	// Update HUD (same as in-game)
	hud_system->update(elapsed_ms, player, score_system);
}

/* Sniper Aiming Mode Functions */

void WorldSystem::enter_sniper_mode() {
	Entity sniper_player = get_sniper_player_entity();
	if (!registry.players.has(sniper_player)) return;
	if (registry.deathTimers.has(sniper_player)) return;

	// Create or get sniper aiming mode component
	SniperAimingMode& sniper = registry.sniperAimingModes.has(sniper_player) 
		? registry.sniperAimingModes.get(sniper_player)
		: registry.sniperAimingModes.emplace(sniper_player);

	if (sniper.active) return; // Already in sniper mode

	// Cache original weapon stats
	if (registry.weapons.has(sniper_player)) {
		Weapon& weapon = registry.weapons.get(sniper_player);
		sniper.original_spread_deg = GameConfig::PLAYER_SHOOT_SPREAD_DEG;
		sniper.original_shell_speed = weapon.shell_proto.shell_speed;
		sniper.original_damage_base = weapon.shell_proto.dmg_base;
		sniper.original_firing_cooldown_ms = weapon.firing_cooldown_ms;
		sniper.original_penetration = weapon.shell_proto.penetration;
		sniper.original_shell_size = weapon.shell_proto.shell_size;
	}

	sniper.active = true;
	sniper.transitioning_in = true;
	sniper.transitioning_out = false;
	sniper.transition_timer_ms = 0.f;
	create_sniper_muzzle_emitters(sniper_player, sniper);
	
	// Enable slow motion audio
	audio_system->set_slow_motion_mode(true, GameConfig::SniperMode::AUDIO_VOLUME_SCALE);
	
	printf("[Sniper Mode] Activated\n");
}

void WorldSystem::exit_sniper_mode() {
	exit_sniper_mode_for(get_sniper_player_entity());
}

void WorldSystem::exit_sniper_mode_for(Entity sniper_player) {
	if (!registry.sniperAimingModes.has(sniper_player)) return;

	SniperAimingMode& sniper = registry.sniperAimingModes.get(sniper_player);
	if (!sniper.active) return; // Not in sniper mode
	sniper.active = false;
	sniper.transitioning_out = true;
	sniper.transitioning_in = false;
	sniper.transition_timer_ms = 0.f;
	destroy_sniper_muzzle_emitters(sniper);

	// Restore original weapon stats
	if (registry.weapons.has(sniper_player)) {
		Weapon& weapon = registry.weapons.get(sniper_player);
		weapon.shell_proto.shell_speed = sniper.original_shell_speed;
		weapon.shell_proto.dmg_base = sniper.original_damage_base;
		weapon.firing_cooldown_ms = sniper.original_firing_cooldown_ms;
		weapon.shell_proto.penetration = sniper.original_penetration;
		weapon.shell_proto.shell_size = sniper.original_shell_size;
	}

	// Disable slow motion audio
	audio_system->set_slow_motion_mode(false);

	printf("[Sniper Mode] Deactivated\n");
}

void WorldSystem::update_sniper_aiming_mode(float elapsed_ms) {
	Entity sniper_player = get_sniper_player_entity();
	if (!registry.sniperAimingModes.has(sniper_player)) return;

	// Don't update sniper mode color effects while frozen (freeze takes priority)
	bool is_frozen = freeze_timer > 0.f;
	SniperAimingMode& sniper = registry.sniperAimingModes.get(sniper_player);

	if (sniper.fired_color_timer_ms > 0.f) {
		sniper.fired_color_timer_ms = std::max(0.f, sniper.fired_color_timer_ms - elapsed_ms);
	}
	
	// Handle transition effects
	if (sniper.transitioning_in || sniper.transitioning_out) {
		sniper.transition_timer_ms += elapsed_ms;
		
		float t = std::min(1.0f, sniper.transition_timer_ms / GameConfig::SniperMode::TRANSITION_DURATION_MS);
		
		// Only update screen color tint if not frozen
		if (!is_frozen && !registry.screenStates.components.empty()) {
			vec3 target_color = sniper.transitioning_in 
				? GameConfig::SniperMode::COLOR_TINT_TARGET 
				: GameConfig::SniperMode::COLOR_TINT_NORMAL;
			vec3 start_color = sniper.transitioning_in 
				? GameConfig::SniperMode::COLOR_TINT_NORMAL 
				: GameConfig::SniperMode::COLOR_TINT_TARGET;
			
			registry.screenStates.components[0].color_tint = start_color * (1.f - t) + target_color * t;
		}
		
		// End transition
		if (sniper.transition_timer_ms >= GameConfig::SniperMode::TRANSITION_DURATION_MS) {
			sniper.transitioning_in = false;
			sniper.transitioning_out = false;
			sniper.transition_timer_ms = 0.f;
			
			// If transitioning out completed, remove the component
			if (!sniper.active) {
				// Restore screen color to normal only if not frozen
				if (!is_frozen && !registry.screenStates.components.empty()) {
					registry.screenStates.components[0].color_tint = GameConfig::SniperMode::COLOR_TINT_NORMAL;
				}
				destroy_sniper_muzzle_emitters(sniper);
				registry.sniperAimingModes.remove(sniper_player);
				return;
			}
		}
	}

	// While sniper mode is active, apply weapon modifications
	if (sniper.active && registry.weapons.has(sniper_player)) {
		Weapon& weapon = registry.weapons.get(sniper_player);
		weapon.shell_proto.shell_speed = GameConfig::SniperMode::SHELL_SPEED;
		weapon.shell_proto.dmg_base = GameConfig::SniperMode::DAMAGE_BASE;
		weapon.firing_cooldown_ms = GameConfig::SniperMode::FIRING_COOLDOWN_MS;
		weapon.shell_proto.penetration = GameConfig::SniperMode::PENETRATION;
		weapon.shell_proto.shell_size = GameConfig::SniperMode::SHELL_SIZE;
	}
	// Update raycast for aiming lines
	if (sniper.active) {
		update_sniper_raycast();
	}
}

// Helper function: Ray-segment intersection
// Returns t value along ray if hit, or -1 if no hit
static float ray_segment_intersection(vec2 ray_origin, vec2 ray_dir, vec2 seg_a, vec2 seg_b) {
	vec2 seg_dir = seg_b - seg_a;
	
	// Solve: ray_origin + t * ray_dir = seg_a + u * seg_dir
	// Cross product to solve the 2D line intersection
	float cross_rd_sd = ray_dir.x * seg_dir.y - ray_dir.y * seg_dir.x;
	
	// Nearly parallel
	if (std::abs(cross_rd_sd) < 0.0001f) return -1.f;
	
	vec2 diff = seg_a - ray_origin;
	float t = (diff.x * seg_dir.y - diff.y * seg_dir.x) / cross_rd_sd;
	float u = (diff.x * ray_dir.y - diff.y * ray_dir.x) / cross_rd_sd;
	
	// Check if intersection is within ray (t > 0) and segment (0 <= u <= 1)
	if (t > 0.0001f && u >= 0.f && u <= 1.f) {
		return t;
	}
	return -1.f;
}

// Helper function: Test ray against entity's mesh bounding box edges
// Returns t value of closest hit, or max_t if no hit
static float ray_mesh_intersection(vec2 ray_origin, vec2 ray_dir, Entity entity, float max_t) {
	if (!registry.meshBoundingBoxes.has(entity)) return max_t;
	if (!registry.motions.has(entity)) return max_t;
	
	const MeshBoundingBox& mesh_bbox = registry.meshBoundingBoxes.get(entity);
	const Motion& motion = registry.motions.get(entity);
	
	// Build transformation matrix
	float cos_a = cosf(motion.angle);
	float sin_a = sinf(motion.angle);
	
	float closest_t = max_t;
	
	for (const Edge& edge : mesh_bbox.edges) {
		// Transform edge vertices to world space
		vec2 local_a = edge.vertices.first;
		vec2 local_b = edge.vertices.second;
		
		// Apply scale
		local_a.x *= motion.scale.x;
		local_a.y *= motion.scale.y;
		local_b.x *= motion.scale.x;
		local_b.y *= motion.scale.y;
		
		// Apply rotation
		vec2 world_a = {
			local_a.x * cos_a - local_a.y * sin_a + motion.position.x,
			local_a.x * sin_a + local_a.y * cos_a + motion.position.y
		};
		vec2 world_b = {
			local_b.x * cos_a - local_b.y * sin_a + motion.position.x,
			local_b.x * sin_a + local_b.y * cos_a + motion.position.y
		};
		
		float t = ray_segment_intersection(ray_origin, ray_dir, world_a, world_b);
		if (t > 0.f && t < closest_t) {
			closest_t = t;
		}
	}
	
	return closest_t;
}

void WorldSystem::update_sniper_raycast() {
	Entity sniper_player = get_sniper_player_entity();
	if (!registry.sniperAimingModes.has(sniper_player)) return;
	if (!registry.motions.has(sniper_player)) return;
	if (!registry.gunPoints.has(sniper_player)) return;
	SniperAimingMode& sniper = registry.sniperAimingModes.get(sniper_player);
	Motion& player_motion = registry.motions.get(sniper_player);
	GunPoint& gunPoint = registry.gunPoints.get(sniper_player);
	
	vec2 mouse_pos = input_system->get_mouse_position();
	
	// Collect all gun point offsets
	std::vector<vec2> gun_offsets;
	gun_offsets.push_back(gunPoint.position);
	for (const GunPointSlot& extra : gunPoint.additional_offsets) {
		gun_offsets.push_back(extra.offset);
	}
	
	sniper.raycast_hits.clear();
	sniper.raycast_hits.resize(gun_offsets.size());
	
	// For each gun point, perform raycast
	for (size_t i = 0; i < gun_offsets.size(); ++i) {
		const vec2& local_offset = gun_offsets[i];
		
		// Calculate world position of gun point
		float cos_angle = cosf(player_motion.angle);
		float sin_angle = sinf(player_motion.angle);
		vec2 gun_world_pos = {
			player_motion.position.x + local_offset.x * cos_angle - local_offset.y * sin_angle,
			player_motion.position.y + local_offset.x * sin_angle + local_offset.y * cos_angle
		};
		
		// Calculate direction towards mouse
		vec2 direction = mouse_pos - gun_world_pos;
		float dist = glm::length(direction);
		if (dist < 0.0001f) {
			direction = vec2(1.f, 0.f);
		} else {
			direction = glm::normalize(direction);
		}
		
		// Raycast against all entities with Enemy component using mesh edges (stop at the closest Enemy mesh hit)
		float closest_t = GameConfig::SniperMode::MAX_RAYCAST_DISTANCE;
		Entity closest_entity = Entity();
		bool hit_found = false;
		
		// Test against all entities that have Enemy component
		for (Entity enemy : registry.enemies.entities) {
			if (!registry.motions.has(enemy)) continue;
			
			// Skip shields - they should not block the raycast
			if (registry.shields.has(enemy)) continue;
			
			// First do a quick AABB pre-check
			if (registry.aabb.has(enemy)) {
				const AxisAlignedBoundingBox& aabb = registry.aabb.get(enemy);
				// Expand AABB slightly for safety
				vec2 aabb_min = aabb.min - vec2(10.f);
				vec2 aabb_max = aabb.max + vec2(10.f);
				
				// Quick AABB ray test
				float t_min_x = (aabb_min.x - gun_world_pos.x) / (std::abs(direction.x) > 0.0001f ? direction.x : 0.0001f);
				float t_max_x = (aabb_max.x - gun_world_pos.x) / (std::abs(direction.x) > 0.0001f ? direction.x : 0.0001f);
				if (t_min_x > t_max_x) std::swap(t_min_x, t_max_x);
				float t_min_y = (aabb_min.y - gun_world_pos.y) / (std::abs(direction.y) > 0.0001f ? direction.y : 0.0001f);
				float t_max_y = (aabb_max.y - gun_world_pos.y) / (std::abs(direction.y) > 0.0001f ? direction.y : 0.0001f);
				if (t_min_y > t_max_y) std::swap(t_min_y, t_max_y);
				
				float t_enter = std::max(t_min_x, t_min_y);
				float t_exit = std::min(t_max_x, t_max_y);
				
				// Skip if AABB not hit or too far
				if (t_enter > t_exit || t_exit < 0.f || t_enter > closest_t) continue;
			}
			
			// Test against mesh edges
			float t = ray_mesh_intersection(gun_world_pos, direction, enemy, closest_t);
			if (t < closest_t) {
				closest_t = t;
				closest_entity = enemy;
				hit_found = true;
			}
		}
		
		// Store result
		SniperAimingMode::RaycastHit& hit = sniper.raycast_hits[i];
		hit.hit = hit_found;
		if (hit_found) {
			hit.hit_point = gun_world_pos + direction * closest_t;
			hit.hit_entity = closest_entity;
		} else {
			// No hit - extend to max distance
			hit.hit_point = gun_world_pos + direction * GameConfig::SniperMode::MAX_RAYCAST_DISTANCE;
			hit.hit_entity = Entity();
		}
	}
}

void WorldSystem::destroy_sniper_muzzle_emitters(SniperAimingMode& sniper) {
	for (Entity emitter : sniper.muzzle_flash_emitters) {
		if (emitter == Entity())
			continue;
		if (registry.motions.has(emitter) || registry.particleEmitters.has(emitter) || registry.renderRequests.has(emitter)) {
			registry.remove_all_components_of(emitter);
		}
	}
	sniper.muzzle_flash_emitters.clear();
}

void WorldSystem::create_sniper_muzzle_emitters(Entity owner, SniperAimingMode& sniper) {
	destroy_sniper_muzzle_emitters(sniper);
	if (!renderer)
		return;
	if (!registry.gunPoints.has(owner))
		return;

	const GunPoint& gunPoint = registry.gunPoints.get(owner);
	auto add_emitter = [&](const vec2& offset) {
		Entity emitter = createParticleEmitter(renderer, owner, ParticleEmitterPreset::SniperMuzzleFlash, offset);
		if (registry.particleEmitters.has(emitter)) {
			ParticleEmitter& emitter_comp = registry.particleEmitters.get(emitter);
			emitter_comp.enabled = false;
		}
		sniper.muzzle_flash_emitters.push_back(emitter);
	};

	add_emitter(gunPoint.position);
	for (const GunPointSlot& slot : gunPoint.additional_offsets) {
		add_emitter(slot.offset);
	}
}
void WorldSystem::cache_sniper_weapon_stats(const Weapon& weapon) {
	Entity sniper_player = get_sniper_player_entity();
	if (!registry.sniperAimingModes.has(sniper_player))
		return;
	SniperAimingMode& sniper = registry.sniperAimingModes.get(sniper_player);
	sniper.original_spread_deg = GameConfig::PLAYER_SHOOT_SPREAD_DEG;
	sniper.original_shell_speed = weapon.shell_proto.shell_speed;
	sniper.original_damage_base = weapon.shell_proto.dmg_base;
	sniper.original_firing_cooldown_ms = weapon.firing_cooldown_ms;
	sniper.original_penetration = weapon.shell_proto.penetration;
	sniper.original_shell_size = weapon.shell_proto.shell_size;
}

Entity WorldSystem::get_sniper_player_entity() const {
	if (is_in_tutorial() && tutorial_system != nullptr) {
		return tutorial_system->getTutorialPlayerEntity();
	}
	return player;
}

float WorldSystem::get_time_scale() const {
	Entity sniper_player = get_sniper_player_entity();
	if (registry.sniperAimingModes.has(sniper_player)) {
		const SniperAimingMode& sniper = registry.sniperAimingModes.get(sniper_player);
		if (sniper.active) {
			return GameConfig::SniperMode::TIME_SCALE;
		}
		// During transitions, interpolate time scale
		if (sniper.transitioning_in || sniper.transitioning_out) {
			float t = std::min(1.0f, sniper.transition_timer_ms / GameConfig::SniperMode::TRANSITION_DURATION_MS);
			if (sniper.transitioning_in) {
				return 1.0f - (1.0f - GameConfig::SniperMode::TIME_SCALE) * t;
			} else {
				return GameConfig::SniperMode::TIME_SCALE + (1.0f - GameConfig::SniperMode::TIME_SCALE) * t;
			}
		}
	}
	return 1.0f;
}

/* End Sniper Aiming Mode Functions */
#include <cassert>
