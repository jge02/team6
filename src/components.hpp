#pragma once
#include "common.hpp"
#include "game_config.hpp"
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include "../ext/stb_image/stb_image.h"

// Player component
struct Player
{
	float damage_factor = 1.0f;
	unsigned int score = 0;
	Entity drift_emitter = Entity();
};

// Enemy Component - enemy metadata and combat behavior
enum class EnemyType { HELLDOG, CRUISER, WARSHIP_CARRIER, BOSS, BOSS_MODULE};

struct Enemy {
	EnemyType type = EnemyType::CRUISER; // enemy classification
	float impact_damage = 1.f;            // damage dealt when colliding with player
	bool has_weapon = true;               // if the enemy has a Weapon component

	bool award_score_on_death = true;
	bool display_health = true;
};

// Boss component
enum class BossState {
	ENTERING,
	FIGHTING
};

struct Boss {
	BossState state = BossState::ENTERING;
	bool can_spawn_black_holes = false;
};

enum class BossModuleType { Turret, Spawner };

struct BossModule {
	Entity boss;    // father
	BossModuleType type = BossModuleType::Turret;
	int   slot = 0;              // attach position number
	vec2  local_offset = { 0,0 };  
	float dmg_forward_ratio = 0.5f; // amount of hurt transfered to father

	// ==== for spawner module ====
	EnemyType spawn_enemy_type = EnemyType::HELLDOG; 
	float spawn_cooldown_ms = 0.f;                  
	float spawn_timer_ms = 0.f;                  
	int   spawn_burst_count = 1;             
};

struct BossMainGun {
};


enum class PowerUpType { NUKE, HEALTH_UP, DAMAGE_UP, SHIELD, FREEZE, GUNPOINT };

struct PowerUp {
	PowerUpType type = PowerUpType::HEALTH_UP;
	bool collected = false;
};



// anything that is touching deadly to the player
struct Deadly
{

};
// Survivable Component - entities that have health
struct Survivable
{
	float max_health = 1;
	float health = 1;
};

// anything the player can eat
struct Eatable
{

};

struct Invincible {
	bool enabled = false;           // currently invincible?
	bool permanent = false;			//Invincible model 
	float timer_ms = 0.f;           // time left in ms
	float duration_ms = GameConfig::PLAYER_HIT_INVINCIBLE_TIME_MS;     // total invincibility duration
};

struct GunPointSlot
{
	vec2 offset = { 0,0 };
	float remaining_ms = 0.f;
	size_t config_index = 0;
};

// Gun Point
struct GunPoint
{
	vec2 position = { 0,0 };
	float angle = 0;
	std::vector<GunPointSlot> additional_offsets;
};

// Armor component - entities with this are involved in armor mechanics
struct Armor
{
	float thickness = 1.0f;
};


struct Shield {
	Entity owner = Entity(); 
};

struct Shell
{
	Entity owner = Entity();               // The entity that fired this shell
	Entity last_ricochet_entity = Entity(); // Last entity the shell ricocheted off
	int last_ricochet_edge_index = -1;     // Index of the last edge that caused ricochet (-1 means none)

	ShellType type = ShellType::AP;
	float penetration = 1.0f;              // Current penetration thickness
	float base_penetration = 1.0f;         // Original penetration thickness
	float dmg_base = 1.0f;
	float dmg_bonus_range = 0.25f;         // actual damage caused = dmg_base * (1 + uniform[0, dmg_bonus_range])
	float shell_speed = 600.f;
	float ricochet_angle_deg = 30.f;       // (incident angle > this) -> ricochet
	float ricochet_pen_factor = 0.9f;      // Penetration reduce ratio after a ricochet
	bool can_ricochet = true;
	vec2 shell_size = { 15.f, 15.f };
	bool is_sniper_shot = false;
};

struct Weapon
{
	Shell shell_proto;                   // Shell loaded
	float firing_cooldown_ms = 300.f;    // Time between shots
};

namespace WeaponPrototypes {
	Weapon create_weapon(ShellType type);
}

// All data relevant to the shape and motion of entities
struct Motion {
	vec2 position = { 0, 0 };
	float angle = 0;
	vec2 velocity = { 0, 0 };
	vec2 prev_velocity = { 0, 0 };
	vec2 prev_position = { 0, 0 };  // Position from previous step
	float drag_coef = 10000.f;
	vec2 scale = { 10, 10 };
	float absolute_velocity = 0;

};

struct CurveMotion {
	float radius = HIGHEST_CURVE_MOTION_RADIUS;
	float angle = 0.0f;
	int direction = 0; // 0 for no direction, 1 for turning right, 2 for turning left
};

// Edge for 2D mesh-based collision detection
struct Edge {
	std::pair<vec2, vec2> vertices; // Two vertices of the edge (from, to) in counter-clockwise order
	vec2 normal;                     // Edge normal for collision response (pointing outwards)
};

// Mesh-based bounding box component for 2D polygon collision detection
struct MeshBoundingBox {
	std::vector<Edge> edges; // Edges forming the collision mesh boundary
	bool is_active = true;   // Whether mesh collision detection is active
	float mass = GameConfig::DFLT_MASS; // Mass for collision physics resolution
};

// AABB rectangle generated/updating from its MeshBoundingBox
struct AxisAlignedBoundingBox {
	vec2 min = {0, 0}; // top-left coordinate (world space)
	vec2 max = {0, 0}; // bottom-right coordinate (world space)
};

// Structure to store collision information
struct Collision
{
	// Note, the first object is stored in the ECS container.entities
	Entity other; // the second object involved in the collision
	std::pair<vec2, vec2> collision_normals; // first from this entity, second from other entity
	int edge_index_entity = -1; // Edge index from the first entity that collided (-1 if not applicable)
	int edge_index_other = -1; // Edge index from the other entity that collided (-1 if not applicable)
	Collision(Entity& other) : other(other), collision_normals(vec2(0), vec2(0)) {};
};

// Data structure for toggling debug mode
struct Debug {
	bool in_debug_mode = 0;
	bool in_freeze_mode = 0;
};
extern Debug debugging;

// Sets the brightness of the screen
struct ScreenState
{
	float darken_screen_factor = -1;
	vec3 color_tint = { 1.f, 1.f, 1.f };
};

// A struct to refer to debugging graphics in the ECS
struct DebugComponent
{
	// Note, an empty struct has size 1
};

// A timer that will be associated to dying player
struct DeathTimer
{
	float counter_ms = 3000;
};

struct LightUp
{
	float counter_ms = 1000;
};

struct HitFlash {
	float timer_ms = 0.f;
	float duration_ms = 40.f; 
};


// Single Vertex Buffer element for non-textured meshes (coloured.vs.glsl & salmon.vs.glsl)
struct ColoredVertex
{
	vec3 position;
	vec3 color;
};

// Single Vertex Buffer element for textured sprites (textured.vs.glsl)
struct TexturedVertex
{
	vec3 position;
	vec2 texcoord;
};

// Mesh datastructure for storing vertex and index buffers with texture coordinates
struct Mesh
{
	static bool loadFromOBJFile(std::string obj_path, std::vector<TexturedVertex>& out_vertices, std::vector<uint16_t>& out_vertex_indices, vec2& out_size, float rotation_angle = 0.f);
	vec2 original_size = {1,1};
	std::vector<TexturedVertex> vertices;
	std::vector<uint16_t> vertex_indices;
};

// Generate a mesh-based bounding box from textured vertex data
MeshBoundingBox generateMeshBoundingBox(const std::vector<TexturedVertex>& vertices, const std::vector<uint16_t>& indices);

// Speed of scrolling backgrounds
struct ScrollSpeed 
{
	float vertical = 0.f;
	float horizontal = 0.f;
};

// Enable for adjusting transparency
struct FlickerOpacity {
	float alpha = 1.f;      
	float elapsed_ms = 0.f;     
	float period_ms = 1200.f;  
	float minimum_alpha = 0.25f;   
	float maximum_alpha = 1.0f;   
	bool  enabled = true;   
};
// ossible AI behavior states
enum class AIIntent { ATTACK, CHASE, RETREAT, DODGE };


// Rewards: 3-parameter model directly mapping to perception

struct Rewards {
	float aggression = 1.0f;  // reward for attacking / approaching player
	float fear = 12.0f;  // penalty for nearby bullets (danger)
	float survival = 5.0f;  // penalty for low HP (self-preservation)
};


// AIComponent: perception and decision data per entity

struct AIComponent {
	EnemyType type = EnemyType::CRUISER;
	float decision_timer_ms = 0.f;
	float decide_interval_ms = 400.f;

	// Perception signals [0,1]
	float hp_norm = 1.f;           // health ratio
	float dist_norm = 1.f;         // 0=close, 1=far
	float incoming_threat = 0.f;   // 0=safe, 1=danger

	// Utility scores
	float attack_score = 0.f;
	float chase_score = 0.f;
	float retreat_score = 0.f;
	float dodge_score = 0.f;

	// Smoothing and stability 
	float smooth_alpha = 0.7f;
	float hysteresis_bonus = 0.05f;
	float noise_amp = 0.25f;

	AIIntent intent = AIIntent::CHASE;
	AIIntent last_intent = AIIntent::CHASE;

	vec2 target_position = { 0, 0 };
	Rewards rewards;  
	float dodge_timer_ms = 0.f;
};

namespace AIPrototypes {
	AIComponent create_ai(EnemyType type);
}

// Text rendering component
struct Text {
	std::string content = "";
	vec3 color = {1.0f, 1.0f, 1.0f}; // White by default
	float scale = 1.0f;
	bool centered = false;
};

// UI Button component
struct UIButton {
	std::string text = "";
	vec3 normal_color = {0.7f, 0.7f, 0.7f};
	vec3 hover_color = {1.0f, 1.0f, 1.0f};
	vec3 current_color = {0.7f, 0.7f, 0.7f};
	bool is_hovered = false;
	bool is_pressed = false;
	int button_id = 0; // For identifying which button was clicked
};

// Menu state and navigation
enum class GameState {
	MAIN_MENU = 0,
	IN_GAME = 1,
	TUTORIAL = 2,
	SCORE_LIST = 3,
	PAUSED = 4,
	TUTORIAL_IN_PROGRESS = 5
};

struct MenuState {
	GameState current_state = GameState::MAIN_MENU;
	GameState previous_state = GameState::MAIN_MENU;
	int selected_button = 0;
	int total_buttons = 0;
};

// Tutorial system components
enum class TutorialStep {
	MOVEMENT = 0,            // Step 1: Move to target
	DRIFT_TUTORIAL = 1,      // Step 2: Hold drift
	SWITCH_AMMO_TUTORIAL = 2, // Switch ammo and fire each type
	AP_TUTORIAL = 3,         // AP shell tutorial
	HE_TUTORIAL = 4,         // HE shell tutorial
	SNIPER_TUTORIAL = 5,      // HE sniper mode tutorial
	BULLET_TUTORIAL = 6,     // Bullet shell tutorial
	RICOCHET_TUTORIAL = 7,   // Ricochet tutorial
	PENETRATION_TUTORIAL = 8,// Block/Penetration tutorial
	COMPLETED = 9            // All steps done
};

struct TutorialState {
	TutorialStep current_step = TutorialStep::MOVEMENT;
	bool step_completed = false;
	float step_timer = 0.f;        // Time spent in current step
	int targets_destroyed = 0;      // For shooting/combat steps
	int hits_taken = 0;             // For dodging step
	vec2 target_position = {0, 0};  // Target position for movement
	bool is_active = false;         // Whether tutorial is running
	
	// Step transition state
	bool in_step_transition = false;  // Whether player is transitioning to next step
	float transition_timer_ms = 0.f;  // Time elapsed in transition
	static constexpr float TRANSITION_DURATION_MS = 1000.f;  // Duration of transition animation (1 second)
	vec2 transition_start_pos = {0, 0};  // Starting position for transition
	bool transition_just_completed = false;  // Flag to clear input when transition completes
	
	// New fields for shell-specific tutorials
	int he_penetrations = 0;        // Count of HE penetrations
	int he_splashes = 0;            // Count of HE splash damage (non-penetration)
	int bullet_kills = 0;           // Count of helldog kills with bullets
	int sniper_kills = 0;           // Count of sniper tutorial kills
	int ricochets = 0;              // Count of ricochets triggered
	int heavy_armor_kills = 0;      // Count of heavy armored cruiser kills
	bool sniper_last_hit_was_sniper = false; // Track sniper hit validity
	float drift_hold_time_ms = 0.f;  // Time spent holding drift in drift tutorial
	// Fields for SWITCH_AMMO_TUTORIAL: shots fired per shell type
	int switch_ap_shots = 0;
	int switch_he_shots = 0;
	int switch_bullet_shots = 0;
};

struct TutorialTarget {
	bool is_destroyed = false;
	int hit_count = 0;              // Number of times hit
	int hits_required = 3;          // Hits needed to destroy
};

// Marker component for entities created as part of the tutorial
struct TutorialEntity {
	// empty marker
};

// SpriteSheet for animation
struct SpriteSheet {
	int cols = 1;
	int rows = 1;
	int startFrame = 0;
	int endFrame = 0;
	float fps = 12.f;
	bool loop = true, pingpong = false, playing = true;
	float acc_ms = 0.f;
	int cur = 0;
	int dir = 1;
};

// UV information of subtexture for animation 
struct SubtextureUV {
	vec2 uvScale = { 1.f, 1.f }; 
	vec2 uvOffset = { 0.f, 0.f };
};


struct RenderLayer {
	int layer = 0; 
};

// Enable to attach on another entity
struct Attach {
	Entity parent{};         
	vec2   local_offset{ 0,0 };
	float  local_angle = 0.f;

	enum class ScaleInherit { 
		None,
		Multiply,
		FlipXOnly };

	ScaleInherit inherit_scale = ScaleInherit::FlipXOnly;

	bool inherit_angle = true; 
	bool inherit_position = true; 


	enum class OnParentMissing {
		DestroyWithParent,
		DetachKeepWorld,
		FreezeInPlace };

	OnParentMissing on_parent_missing = OnParentMissing::DestroyWithParent;

	vec2 base_scale{ 1.f, 1.f };
};

struct EnemyHPLabel {
	Entity enemy; // owner
};

struct HealthBar {

	vec2 size = { 60.f, 6.f };
	vec2 offset = { 0.f, -80.f };
	vec3 full_color = { 1.0f, 0.1f, 0.1f }; 
	vec3 empty_color = { 1.0f, 0.1f, 0.1f };

	Entity bar_entity = Entity();
};


struct DamageEvent {
	vec2 position{0,0};
	int amount = 0;
};

struct DamagePopup {
	float remaining_ms = 1500.f;
};

struct DestroyOnAnimEnd {};

struct Drifting {
	float original_drag = 10000.f;
};

struct SpawnedExplosion {};

enum class ParticleEmitterPreset {
	Custom = 0,
	DriftThruster,
	BlackHoleSingularity,
	SniperMuzzleFlash,
	SniperTrail,
	EnemyDamageBurst,
	EnemyShellTrail
};

struct ParticleState {
	vec2 position = { 0.f, 0.f };
	vec2 velocity = { 0.f, 0.f };
	float lifetime_ms = 1000.f;
	float remaining_ms = 1000.f;
	float start_size = 10.f;
	float end_size = 1.f;
	vec3 start_color = { 1.f, 1.f, 1.f };
	vec3 end_color = { 1.f, 1.f, 1.f };
	float start_alpha = 1.f;
	float end_alpha = 0.f;
	float rotation = 0.f;
	float rotation_speed = 0.f;
	float current_size = 1.f;
	vec3 current_color = { 1.f, 1.f, 1.f };
	float current_alpha = 1.f;
	float angular_velocity = 0.f;
	float radial_distance = 0.f;
	float radial_shrink_rate = 0.f;
};

struct ParticleEmitter {
	ParticleEmitterPreset preset = ParticleEmitterPreset::Custom;
	Entity owner = Entity();
	vec2 local_offset = { 0.f, 0.f };
	bool enabled = false;
	bool align_to_owner_angle = true;
	bool align_to_owner_velocity = false;
	vec2 base_direction = vec2(-1.f, 0.f);
	float direction_spread_deg = 12.f;
	float spawn_radius = 8.f;
	bool orbit_mode = false;
	bool auto_destroy_when_empty = false;

	size_t max_particles = 128;
	float emission_rate = 60.f; // particles per second
	float min_lifetime_ms = 200.f;
	float max_lifetime_ms = 600.f;
	float min_speed = 50.f;
	float max_speed = 200.f;
	float start_size = 12.f;
	float end_size = 2.f;
	vec3 start_color = { 1.f, 1.f, 1.f };
	vec3 end_color = { 0.3f, 0.3f, 0.3f };
	float start_alpha = 1.f;
	float end_alpha = 0.f;
	vec2 acceleration = { 0.f, 0.f };
	float drag = 0.f;
	float radial_pull = 0.f;
	float swirl_strength = 0.f;

	float emission_accumulator = 0.f;
	std::vector<ParticleState> particles;
};

struct BlackHole {
	float strength = GameConfig::BLACK_HOLE_DEFAULT_STRENGTH;
	float radius = GameConfig::BLACK_HOLE_RADIUS;
	float drift_radius = GameConfig::BLACK_HOLE_DRIFT_RADIUS;
	float duration_ms = GameConfig::BLACK_HOLE_DURATION_MS;
	float elapsed_ms = 0.f;
	Entity particle_emitter = Entity();
	float damage_radius = GameConfig::BLACK_HOLE_DAMAGE_RADIUS;
	float damage_radius_factor = GameConfig::BLACK_HOLE_DAMAGE_RADIUS_RATIO;
	float particle_spawn_radius_factor = GameConfig::BLACK_HOLE_PARTICLE_SPAWN_RADIUS_RATIO;
	float visual_radius_factor = 1.f;
	std::unordered_map<unsigned int, float> damage_cooldowns;
	vec2 base_scale = { GameConfig::BLACK_HOLE_RADIUS, GameConfig::BLACK_HOLE_RADIUS };
	bool collapsing = false;
	float base_particle_rate = GameConfig::BLACK_HOLE_PARTICLE_RATE;
	float base_particle_start_size = GameConfig::BLACK_HOLE_PARTICLE_START_SIZE;
	float base_particle_end_size = GameConfig::BLACK_HOLE_PARTICLE_END_SIZE;
	float base_particle_min_speed = GameConfig::BLACK_HOLE_PARTICLE_MIN_SPEED;
	float base_particle_max_speed = GameConfig::BLACK_HOLE_PARTICLE_MAX_SPEED;
	float base_particle_start_alpha = GameConfig::BLACK_HOLE_PARTICLE_START_ALPHA;
	float base_particle_end_alpha = GameConfig::BLACK_HOLE_PARTICLE_END_ALPHA;
};

struct SniperAimingMode {
	bool active = false;
	float transition_timer_ms = 0.f;
	bool transitioning_in = false;
	bool transitioning_out = false;
	
	// Cache original weapon stats to restore when exiting sniper mode
	float original_spread_deg = GameConfig::PLAYER_SHOOT_SPREAD_DEG;
	float original_shell_speed = GameConfig::HE_SHELL_SPEED;
	float original_damage_base = GameConfig::HE_DAMAGE_BASE;
	float original_firing_cooldown_ms = GameConfig::HE_FIRING_COOLDOWN_MS;
	float original_penetration = GameConfig::HE_PENETRATION;
	vec2 original_shell_size = GameConfig::SHELL_SIZE;
	
	// Raycast hit info for aiming line visualization
	struct RaycastHit {
		bool hit = false;
		vec2 hit_point = { 0.f, 0.f };
		Entity hit_entity = Entity();
	};
	std::vector<RaycastHit> raycast_hits; // One per gunpoint
	float fired_color_timer_ms = 0.f;
	std::vector<Entity> muzzle_flash_emitters;
};


/**
 * The following enumerators represent global identifiers refering to graphic
 * assets. For example TEXTURE_ASSET_ID are the identifiers of each texture
 * currently supported by the system.
 *
 * So, instead of referring to a game asset directly, the game logic just
 * uses these enumerators and the RenderRequest struct to inform the renderer
 * how to structure the next draw command.
 *
 * There are 2 reasons for this:
 *
 * First, game assets such as textures and meshes are large and should not be
 * copied around as this wastes memory and runtime. Thus separating the data
 * from its representation makes the system faster.
 *
 * Second, it is good practice to decouple the game logic from the render logic.
 * Imagine, for example, changing from OpenGL to Vulkan, if the game logic
 * depends on OpenGL semantics it will be much harder to do the switch than if
 * the renderer encapsulates all asset data and the game logic is agnostic to it.
 *
 * The final value in each enumeration is both a way to keep track of how many
 * enums there are, and as a default value to represent uninitialized fields.
 */

enum class TEXTURE_ASSET_ID {
	FISH = 0,
	ICON_AP = FISH + 1,
	ICON_HE = ICON_AP + 1,
	ICON_BULLET = ICON_HE + 1,
	CRUISER = ICON_BULLET + 1,
	CRUISER_DAMAGED_1 = CRUISER + 1,
	CRUISER_DAMAGED_2 = CRUISER_DAMAGED_1 + 1,
	CRUISER_1 = CRUISER_DAMAGED_2 + 1,
	CRUISER_1_DAMAGED_1 = CRUISER_1 + 1,
	CRUISER_1_DAMAGED_2 = CRUISER_1_DAMAGED_1 + 1,
	PLAYER_1 = CRUISER_1_DAMAGED_2 + 1,
	DARKSTARTS = PLAYER_1 + 1,
	PLANTS = DARKSTARTS + 1,
	BACKGROUND_1 = PLANTS + 1,
	BULLET_1 = BACKGROUND_1 + 1,
	BULLET_2 = BULLET_1 + 1,
	FLAME_1 = BULLET_2 + 1,
	FONT_ATLAS = FLAME_1 + 1,
	HELLDOG = FONT_ATLAS + 1,
	HELLDOG_DAMAGED_1 = HELLDOG + 1,
	BOSS_1_BODY = HELLDOG_DAMAGED_1 + 1,
	BOSS_1_DAMAGED_1 = BOSS_1_BODY + 1,
	BOSS_1_DAMAGED_2 = BOSS_1_DAMAGED_1 + 1,
	BOSS_1_MODULE_1 = BOSS_1_DAMAGED_2 + 1,
	BOSS_1_WEAPON_1 = BOSS_1_MODULE_1 + 1,
	BOSS_2_BODY = BOSS_1_WEAPON_1 + 1,
	BOSS_2_BODY_DAMAGED_1 = BOSS_2_BODY + 1,
	BOSS_2_BODY_DAMAGED_2 = BOSS_2_BODY_DAMAGED_1 + 1,
	BOSS_2_MODULE = BOSS_2_BODY_DAMAGED_2 + 1,
	BOSS_2_MODULE_DAMAGED_1 = BOSS_2_MODULE + 1,
	BOSS_2_MODULE_DAMAGED_2 = BOSS_2_MODULE_DAMAGED_1 + 1,
	BOSS_2_SPAWNER = BOSS_2_MODULE_DAMAGED_2 + 1,
	BOSS_2_SPAWNER_DAMAGED_1 = BOSS_2_SPAWNER + 1,
	BOSS_2_SPAWNER_DAMAGED_2 = BOSS_2_SPAWNER_DAMAGED_1 + 1,
	BOSS_3_BODY = BOSS_2_SPAWNER_DAMAGED_2 + 1,
	BOSS_3_BODY_DAMAGED_1 = BOSS_3_BODY + 1,
	BOSS_3_BODY_DAMAGED_2 = BOSS_3_BODY_DAMAGED_1 + 1,
	BOSS_3_MODULE = BOSS_3_BODY_DAMAGED_2 + 1,
	BOSS_3_MODULE_DAMAGED_1 = BOSS_3_MODULE + 1,
	BOSS_3_MODULE_DAMAGED_2 = BOSS_3_MODULE_DAMAGED_1 + 1,
	EXPLOUSURE_1 = BOSS_3_MODULE_DAMAGED_2 + 1,
	EXPLOUSURE_2 = EXPLOUSURE_1 + 1,
	EXPLOUSURE_3 = EXPLOUSURE_2 + 1,
	SHIELD = EXPLOUSURE_3 + 1,
	SHIELD_DAMAGED_1 = SHIELD + 1,
	POWER_UP_SHIELD = SHIELD_DAMAGED_1 + 1,
	POWER_UP_FREEZE = POWER_UP_SHIELD + 1,
	POWER_UP_GUNPOINT = POWER_UP_FREEZE + 1,
	BLACK_HOLE = POWER_UP_GUNPOINT + 1,
	TEXTURE_COUNT = BLACK_HOLE + 1
};
const int texture_count = (int)TEXTURE_ASSET_ID::TEXTURE_COUNT;

enum class EFFECT_ASSET_ID {
	COLOURED = 0,
	EGG = COLOURED + 1,
	SALMON = EGG + 1,
	TEXTURED = SALMON + 1,
	WATER = TEXTURED + 1,
	SCROLLING_BACKGROUND = WATER + 1,
	TEXT = SCROLLING_BACKGROUND + 1,
	PARTICLE = TEXT + 1,
	EFFECT_COUNT = PARTICLE + 1
};
const int effect_count = (int)EFFECT_ASSET_ID::EFFECT_COUNT;

enum class GEOMETRY_BUFFER_ID {
	SPRITE = 0,
	EGG = SPRITE + 1,
	CRUISER = EGG + 1,
	CRUISER_1 = CRUISER + 1,
	BULLET_1 = CRUISER_1 + 1,
	DEBUG_LINE = BULLET_1 + 1,
	SCREEN_TRIANGLE = DEBUG_LINE + 1,
	TEXT_QUAD = SCREEN_TRIANGLE + 1,
	HELLDOG = TEXT_QUAD + 1,
	PLAYER_1 = HELLDOG + 1,
	BOSS_1_MAIN_BODY = PLAYER_1 + 1,
	BOSS_1_MODULE_1 = BOSS_1_MAIN_BODY + 1,
	BOSS_1_WEAPON_1 = BOSS_1_MODULE_1 + 1,
	BOSS_2_MAIN_BODY = BOSS_1_WEAPON_1 + 1,
	BOSS_2_SPAWNER = BOSS_2_MAIN_BODY + 1,
	BOSS_2_MODULE = BOSS_2_SPAWNER + 1,
	BOSS_3_MAIN_BODY = BOSS_2_MODULE + 1,
	BOSS_3_MODULE = BOSS_3_MAIN_BODY + 1,
	SHIELD = BOSS_3_MODULE + 1,
	GEOMETRY_COUNT = SHIELD + 1
};
const int geometry_count = (int)GEOMETRY_BUFFER_ID::GEOMETRY_COUNT;

struct RenderRequest {
	TEXTURE_ASSET_ID used_texture = TEXTURE_ASSET_ID::TEXTURE_COUNT;
	EFFECT_ASSET_ID used_effect = EFFECT_ASSET_ID::EFFECT_COUNT;
	GEOMETRY_BUFFER_ID used_geometry = GEOMETRY_BUFFER_ID::GEOMETRY_COUNT;
};

// components.hpp
struct DamageSkins {
	TEXTURE_ASSET_ID teture_normal = TEXTURE_ASSET_ID::BOSS_1_BODY;
	TEXTURE_ASSET_ID texture_1 = TEXTURE_ASSET_ID::BOSS_1_DAMAGED_1;
	TEXTURE_ASSET_ID texture_2 = TEXTURE_ASSET_ID::BOSS_1_DAMAGED_2;

	float mid_threshold = 0.5f;   
	float low_threshold = 0.25f;  
	int   stage = -1;   
};

