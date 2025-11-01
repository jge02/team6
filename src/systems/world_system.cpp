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
#include <unordered_map>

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
#include "ai_system.hpp"
#include "attach_system.hpp"
#include "tutorial_system.hpp" 


using namespace GameConfig;

float player_drag_coef = PLAYER_DRAG_COEF_BASIC;
bool is_fps_shown = false;
bool is_fps_changes = false;
float accumulated_time_for_fps = 0.f;
float accumulated_time_for_enemy_HP = 0.f;
int frame_count = 0;
unsigned int prev_points = 0;
float fps_prev_interval = 0.f;
float player_prev_health = (float)PLAYER_MAX_HEALTH;
float player_prev_max_health = (float)PLAYER_MAX_HEALTH;

Entity fps_display;
Entity shell_type_display;
Entity points_display;
Entity player_health_display;

// create the space world
WorldSystem::WorldSystem() {
	// Seeding rng with random device
	rng = std::default_random_engine(std::random_device()());

	// Create systems
	damage_system = new DamageSystem(&rng);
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
	
	Mix_AllocateChannels(MAX_AUDIO_CHANNELS);

	// Load audio using audio system
	if (!audio_system->load_music("background", audio_path("space_bgm.wav"))) {
		fprintf(stderr, "Failed to load background music\n");
		return nullptr;
	}
	if (!audio_system->load_sound("collision_damage", audio_path("collision_damage.wav"))) {
		fprintf(stderr, "Failed to load death sound\n");
		return nullptr;
	}
	if (!audio_system->load_sound("eat", audio_path("eat_sound.wav"))) {
		fprintf(stderr, "Failed to load eat sound\n");
		return nullptr;
	}
	if (!audio_system->load_sound("shoot", audio_path("shoot.wav"))) {
		fprintf(stderr, "Failed to load shoot sound\n");
		return nullptr;
	}
	if (!audio_system->load_sound("enemyDeath", audio_path("enemy_death.wav"))) {
		fprintf(stderr, "Failed to load shoot sound\n");
		return nullptr;
	}
	if (!audio_system->load_sound("ricochet", audio_path("Ricochet2.wav"))) {
		fprintf(stderr, "Failed to load shoot sound\n");
		return nullptr;
	}
	if (!audio_system->load_sound("player_death", audio_path("player_death.wav"))) {
		fprintf(stderr, "Failed to load shoot sound\n");
		return nullptr;
	}
	if (!audio_system->load_sound("hit_shell", audio_path("Damage.wav"))) {
		fprintf(stderr, "Failed to load shoot sound\n");
		return nullptr;
	}
	if (!audio_system->load_sound("block_shell", audio_path("block_shell.wav"))) {
		fprintf(stderr, "Failed to load shoot sound\n");
		return nullptr;
	}

	
	score_system = new ScoreSystem(window);

	return window;
}

void WorldSystem::init(RenderSystem* renderer_arg) {
	this->renderer = renderer_arg;
	// Playing background music indefinitely
	audio_system->play_music();
	fprintf(stderr, "Loaded music\n");

	// Initialize menu system
	menu_system->init(renderer_arg);

	// Initialize tutorial system
	tutorial_system->init(renderer_arg);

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
	
	if (current_state == GameState::IN_GAME && previous_state != GameState::IN_GAME) {
		restart_game();
	} else if (current_state == GameState::TUTORIAL_IN_PROGRESS && previous_state != GameState::TUTORIAL_IN_PROGRESS) {
		tutorial_system->startTutorial();
	}
	previous_state = current_state;
	
	// Handle state-specific updates
	if (is_in_game()) {
		// Update AI system
		ai_system->update_decision(elapsed_ms_since_last_update, player);
		
		// Update player movement
		movement_system->update_player_movement(player, input_system, elapsed_ms_since_last_update,
		                                        window_width_px, window_height_px);

		// Update enemy movement
		movement_system->update_enemies_movement(elapsed_ms_since_last_update);

		// Update shooting systems
		vec2 mouse_pos = input_system->get_mouse_position();
		bool mouse_held = input_system->is_mouse_button_held(GLFW_MOUSE_BUTTON_LEFT);
		shooting_system->update_player_shooting(elapsed_ms_since_last_update, player, mouse_pos,
		                                        mouse_held, renderer, audio_system);
		shooting_system->update_enemy_shooting(elapsed_ms_since_last_update, player, renderer);
		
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

		// Spawn entities
		spawning_system->update_spawning(elapsed_ms_since_last_update, renderer, current_speed,
		                                  window_width_px, window_height_px);

		// Process death timers and check for game restart
		if (cleanup_system->process_death_timers(elapsed_ms_since_last_update, audio_system)) {
			restart_game();
			return true;
		}

		// Update invincibility timers
		cleanup_system->update_invincible(elapsed_ms_since_last_update);

		// Update and remove expired light-up effects
		cleanup_system->update_lightup_effects(elapsed_ms_since_last_update);

		// Update flicker effects
		flicker_system->update_flicker(elapsed_ms_since_last_update);

		// Update animation
		animation_system->update_animation(elapsed_ms_since_last_update);
	} else if (is_in_tutorial()) {
		// Handle tutorial-specific updates
		update_tutorial_step(elapsed_ms_since_last_update);
	}

	auto key_states = input_system->get_movement_keys();
	static bool prev_toggle_fps = false;

	if (key_states.toggle_fps_display && !prev_toggle_fps) {
		is_fps_shown = !is_fps_shown;
	}

	prev_toggle_fps = key_states.toggle_fps_display;

	if (!is_fps_shown) {
		registry.remove_all_components_of(fps_display);
	}

	// Calculate fps of the previos interval
	accumulated_time_for_fps += elapsed_ms_since_last_update;
	frame_count++;
	if (accumulated_time_for_fps >= FPS_UPDATE_INTERVAL_MS) {
		fps_prev_interval = ((float)frame_count) / (accumulated_time_for_fps / 1000.f);
		accumulated_time_for_fps = 0.f;
		frame_count = 0;
		is_fps_changes = true;
	}

	if (is_fps_shown && is_fps_changes) {
		registry.remove_all_components_of(fps_display);
		fps_display = createText("FPS: " + std::to_string((int)fps_prev_interval),
			FPS_LABEL_POS, FPS_LABEL_SIZE, FPS_LABEL_COLOR, true);
		is_fps_changes = false;
	}

	if (score_system->get_score() != prev_points) {
		registry.remove_all_components_of(points_display);
		points_display = createText("Points: " + std::to_string(score_system->get_score()),
			POINTS_LABEL_POS, POINTS_LABEL_SIZE, POINTS_LABEL_COLOR, true);
		prev_points = score_system->get_score();
	}
	
	if (registry.survivables.has(player)
	&& (registry.survivables.get(player).health != player_prev_health
	|| registry.survivables.get(player).max_health != player_prev_max_health)) {
		registry.remove_all_components_of(player_health_display);
		if (registry.survivables.get(player).health >= 0.0f && player_prev_health > 0.0f) {
			player_health_display = createText("Player HP: " +
				std::to_string((int)registry.survivables.get(player).health) + "/" +
				std::to_string((int)registry.survivables.get(player).max_health),
				PLAYER_HP_LABEL_POS, PLAYER_HP_LABEL_SIZE, PLAYER_HP_LABEL_COLOR, true);
		} else {
			// Handle case when player health drops to 0 or below
			player_health_display = createText("Player HP: 0/" +
				std::to_string((int)registry.survivables.get(player).max_health),
				PLAYER_HP_LABEL_POS, PLAYER_HP_LABEL_SIZE, PLAYER_HP_LABEL_COLOR, true);
		}
		player_prev_health = registry.survivables.get(player).health;
		player_prev_max_health = registry.survivables.get(player).max_health;
	}

	// Update Enemy HP labels at fixed intervals
	if (accumulated_time_for_enemy_HP >= ENEMY_HP_LABEL_UPDATE_INTERVAL_MS) {
		// Remove labels for dead or invalid enemies
		for (int i = (int)registry.enemyHPLabels.size() - 1; i >= 0; --i) {
			Entity label_entity = registry.enemyHPLabels.entities[i];
			const EnemyHPLabel& hpLabel = registry.enemyHPLabels.components[i];
			Entity enemy = hpLabel.enemy;

			// Remove label if enemy is dead or doesn't have essential components
			if (!registry.motions.has(enemy) || !registry.survivables.has(enemy)) {
				registry.remove_all_components_of(label_entity);
			}
		}
		
		// <Enemy Entity ID, its HP Label Entity>
		std::unordered_map<unsigned int, Entity> enemy_to_label;
		for (size_t i = 0; i < registry.enemyHPLabels.size(); ++i) {
			Entity label_entity = registry.enemyHPLabels.entities[i];
			const EnemyHPLabel& hpLabel = registry.enemyHPLabels.components[i];
			enemy_to_label[(unsigned int)hpLabel.enemy] = label_entity;
		}

		// Update or create labels for all valid enemies
		for (Entity enemy : registry.deadlys.entities) {
			if (!registry.motions.has(enemy) || !registry.survivables.has(enemy)) continue;

			const Survivable& survivable = registry.survivables.get(enemy);
			std::string hp_text = "HP: " + std::to_string((int)survivable.health) + 
			                      "/" + std::to_string((int)survivable.max_health);

			auto it = enemy_to_label.find((unsigned int) enemy);
			if (it != enemy_to_label.end()) {
				// Update existing HP label
				Entity label = it->second;
				Text& text = registry.texts.get(label);
				if (text.content != hp_text) {
					text.content = hp_text;
				}
				
				// Remove flicker effect
				if (registry.flickerOpacities.has(label)) {
					registry.flickerOpacities.remove(label);
				}
			} else {
				// Create new HP label
				const Motion& motion = registry.motions.get(enemy);
				Entity label = createText(
					hp_text,
					motion.position + ENEMY_HP_LABEL_OFFSET,
					ENEMY_HP_LABEL_SIZE,
					ENEMY_HP_LABEL_COLOR,
					true
				);

				// Mark owner
				EnemyHPLabel& hpLabel = registry.enemyHPLabels.emplace(label);
				hpLabel.enemy = enemy;

				// Attach to enemy
				Attach& attach = registry.attaches.emplace(label);
				attach.parent = enemy;
				attach.local_offset = ENEMY_HP_LABEL_OFFSET;
				attach.on_parent_missing = Attach::OnParentMissing::DestroyWithParent;
				attach.inherit_position = true;
				attach.inherit_angle = false;
			}
		}

		accumulated_time_for_enemy_HP = 0.f;
	}

	accumulated_time_for_enemy_HP += elapsed_ms_since_last_update;
	return true;
}

// Reset the world state to its initial state
void WorldSystem::restart_game() {
	// Reset score
	score_system->reset_score();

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

	// restore player drag_coef
	if (registry.motions.has(player)) {
		Motion& motion = registry.motions.get(player);
		motion.drag_coef = player_drag_coef;
	}

	// Add gun point component directly to the player
	GunPoint& player_gunPoint = registry.gunPoints.emplace(player);
	player_gunPoint.position = PLAYER_GUNPOINT_OFFSET;
	player_gunPoint.angle = 0.f;

	if (is_fps_shown) {
		registry.remove_all_components_of(fps_display);
		fps_display = createText("FPS: " + std::to_string((int)fps_prev_interval),
			FPS_LABEL_POS, FPS_LABEL_SIZE, FPS_LABEL_COLOR, true);
	}

	shell_type_display = createText("Shell Type: AP",
		SHELL_TYPE_LABEL_POS, SHELL_TYPE_LABEL_SIZE, SHELL_TYPE_LABEL_COLOR, true);

	prev_points = 0;

	points_display = createText("Points: 0",
		POINTS_LABEL_POS, POINTS_LABEL_SIZE, POINTS_LABEL_COLOR, true);

	player_prev_health = registry.survivables.get(player).health;
	player_prev_max_health = registry.survivables.get(player).max_health;

	player_health_display = createText(
		"Player HP: " + std::to_string((int)player_prev_health) + "/" + std::to_string((int)player_prev_max_health),
		PLAYER_HP_LABEL_POS, PLAYER_HP_LABEL_SIZE, PLAYER_HP_LABEL_COLOR, true);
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
							surv.health = std::min(surv.max_health, surv.health + FISH_HEAL_AMOUNT);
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
					else if (pu.type == PowerUpType::NUKE) {
						std::vector<Entity> enemies_to_remove = registry.deadlys.entities;
						for (Entity e : enemies_to_remove) {
							registry.remove_all_components_of(e);
						}
						printf("[PowerUp] NUKE activated! All enemies destroyed.\n");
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
							surv.health = std::min(surv.max_health, surv.health + 1.0f);
							printf("[PowerUp] Player healed +1 HP (%.1f / %.1f)\n",surv.health, surv.max_health);
						}
					}
					else if (pu.type == PowerUpType::DAMAGE_UP) {
						if (registry.players.has(entity_other)) {
							Player& player_comp = registry.players.get(entity_other);
							player_comp.damage_factor *= 1.2f;
							printf("[PowerUp] Player damage boosted * 1.2\n");
						}
					}
					else if (pu.type == PowerUpType::NUKE) {
						std::vector<Entity> enemies_to_remove = registry.deadlys.entities;
						for (Entity e : enemies_to_remove) {
							registry.remove_all_components_of(e);
						}
						printf("[PowerUp] NUKE activated! All enemies destroyed.\n");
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
	return bool(glfwWindowShouldClose(window));
}

// On key callback
void WorldSystem::on_key(int key, int, int action, int mod) {
	// key is of 'type' GLFW_KEY_
	// action can be GLFW_PRESS GLFW_RELEASE GLFW_REPEAT

	// Handle tutorial input
	if (is_in_tutorial()) {
		if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
			tutorial_system->endTutorial();
			menu_system->switchToState(GameState::MAIN_MENU);
			return;
		}
		input_system->handle_keyboard(key, action, mod);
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
		/// TODO: Switch to pause menu
		// menu_system->switchToState(GameState::MAIN_MENU);
		glfwSetWindowShouldClose(window, GLFW_TRUE);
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
		if (key == GLFW_KEY_1) {
			// Switch to AP
			Weapon ap_weapon = WeaponPrototypes::create_weapon(ShellType::AP);
			if (registry.weapons.has(player)) {
				registry.weapons.get(player) = ap_weapon;
			} else {
				registry.weapons.emplace(player, ap_weapon);
			}
			printf("Switched to AP shells\n");
			registry.remove_all_components_of(shell_type_display);
			shell_type_display = createText("Shell Type: AP",
				SHELL_TYPE_LABEL_POS, SHELL_TYPE_LABEL_SIZE, SHELL_TYPE_LABEL_COLOR, true);
		}
		else if (key == GLFW_KEY_2) {
			// Switch to HE
			Weapon he_weapon = WeaponPrototypes::create_weapon(ShellType::HE);
			if (registry.weapons.has(player)) {
				registry.weapons.get(player) = he_weapon;
			} else {
				registry.weapons.emplace(player, he_weapon);
			}
			printf("Switched to HE shells\n");
			registry.remove_all_components_of(shell_type_display);
			shell_type_display = createText("Shell Type: HE",
				SHELL_TYPE_LABEL_POS, SHELL_TYPE_LABEL_SIZE, SHELL_TYPE_LABEL_COLOR, true);
		}
		else if (key == GLFW_KEY_3) {
		// Switch to Bullet
		Weapon bullet_weapon = WeaponPrototypes::create_weapon(ShellType::Bullet);
		if (registry.weapons.has(player)) {
				registry.weapons.get(player) = bullet_weapon;
			} else {
				registry.weapons.emplace(player, bullet_weapon);
			}
			printf("Switched to Bullet shells\n");
			registry.remove_all_components_of(shell_type_display);
			shell_type_display = createText("Shell Type: Bullet",
				SHELL_TYPE_LABEL_POS, SHELL_TYPE_LABEL_SIZE, SHELL_TYPE_LABEL_COLOR, true);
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
	} else {
		menu_system->onMouseButton(button, action, mods);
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

Entity WorldSystem::createText(const std::string& content, vec2 position, float scale, vec3 color, bool centered) {
	Entity text_entity = Entity();

	// Add motion component
	Motion& motion = registry.motions.emplace(text_entity);
	motion.position = position;
	motion.scale = { scale, scale };

	// Add text component
	Text& text = registry.texts.emplace(text_entity);
	text.content = content;
	text.color = color;
	text.scale = scale;
	text.centered = centered;

	// Add render request
	RenderRequest& render_request = registry.renderRequests.emplace(text_entity);
	render_request.used_texture = TEXTURE_ASSET_ID::FONT_ATLAS;
	render_request.used_effect = EFFECT_ASSET_ID::TEXT;
	render_request.used_geometry = GEOMETRY_BUFFER_ID::TEXT_QUAD;

	return text_entity;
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
		movement_system->update_player_movement(player_entity, input_system, elapsed_ms,
		                                        window_width_px, window_height_px);

		// Update player shooting
		vec2 mouse_pos = input_system->get_mouse_position();
		bool mouse_held = input_system->is_mouse_button_held(GLFW_MOUSE_BUTTON_LEFT);
		shooting_system->update_player_shooting(elapsed_ms, player_entity, mouse_pos,
		                                        mouse_held, renderer, audio_system);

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
	cleanup_system->update_lightup_effects(elapsed_ms);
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

				// Update tutorial state
				for (Entity tutorial_entity : registry.tutorialStates.entities) {
					TutorialState& tutorial_state = registry.tutorialStates.get(tutorial_entity);
					if (tutorial_state.is_active) {
						tutorial_state.targets_destroyed++;
						break;
					}
				}

				registry.remove_all_components_of(entity);
			}
		}
	}
}
