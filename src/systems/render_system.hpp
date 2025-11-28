#pragma once

#include <array>
#include <utility>

#include "common.hpp"
#include "components.hpp"
#include "tiny_ecs.hpp"

// System responsible for setting up OpenGL and for rendering all the
// visual entities in the game
class RenderSystem {
	/**
	 * The following arrays store the assets the game will use. They are loaded
	 * at initialization and are assumed to not be modified by the render loop.
	 *
	 * Whenever possible, add to these lists instead of creating dynamic state
	 * it is easier to debug and faster to execute for the computer.
	 */
	std::array<GLuint, texture_count> texture_gl_handles;
	std::array<ivec2, texture_count> texture_dimensions;

	// Make sure these paths remain in sync with the associated enumerators.
	// Associated id with .obj path
	const std::vector < std::pair<GEOMETRY_BUFFER_ID, std::string>> mesh_paths =
	{
		// specify meshes of other assets here
		std::pair<GEOMETRY_BUFFER_ID, std::string>(GEOMETRY_BUFFER_ID::CRUISER, mesh_path("cruiser.obj")),
		std::pair<GEOMETRY_BUFFER_ID, std::string>(GEOMETRY_BUFFER_ID::BULLET_1, mesh_path("bullet_1.obj")),
		std::pair<GEOMETRY_BUFFER_ID, std::string>(GEOMETRY_BUFFER_ID::HELLDOG, mesh_path("helldog.obj")),
		std::pair<GEOMETRY_BUFFER_ID, std::string>(GEOMETRY_BUFFER_ID::CRUISER_1, mesh_path("cruiser_1.obj")),
		std::pair<GEOMETRY_BUFFER_ID, std::string>(GEOMETRY_BUFFER_ID::PLAYER_1, mesh_path("player_1.obj")),
		std::pair<GEOMETRY_BUFFER_ID, std::string>(GEOMETRY_BUFFER_ID::BOSS_1_MAIN_BODY, mesh_path("boss_1_main_body.obj")),
		std::pair<GEOMETRY_BUFFER_ID, std::string>(GEOMETRY_BUFFER_ID::BOSS_1_MODULE_1, mesh_path("boss_1_module_1.obj")),
		std::pair<GEOMETRY_BUFFER_ID, std::string>(GEOMETRY_BUFFER_ID::BOSS_1_WEAPON_1, mesh_path("boss_1_weapon_1.obj")),
		std::pair<GEOMETRY_BUFFER_ID, std::string>(GEOMETRY_BUFFER_ID::SHIELD, mesh_path("shield.obj")),
		std::pair<GEOMETRY_BUFFER_ID, std::string>(GEOMETRY_BUFFER_ID::BOSS_2_MAIN_BODY, mesh_path("boss_2_main_body.obj")),
		std::pair<GEOMETRY_BUFFER_ID, std::string>(GEOMETRY_BUFFER_ID::BOSS_2_MODULE, mesh_path("boss_2_module.obj")),
		std::pair<GEOMETRY_BUFFER_ID, std::string>(GEOMETRY_BUFFER_ID::BOSS_2_SPAWNER, mesh_path("boss_2_spawner.obj")),
		std::pair<GEOMETRY_BUFFER_ID, std::string>(GEOMETRY_BUFFER_ID::BOSS_3_MAIN_BODY, mesh_path("boss_3_main_body.obj")),
		std::pair<GEOMETRY_BUFFER_ID, std::string>(GEOMETRY_BUFFER_ID::BOSS_3_MODULE, mesh_path("boss_3_module.obj")),
	};

	// Make sure these paths remain in sync with the associated enumerators.
	const std::array<std::string, texture_count> texture_paths = {
			textures_path("green_fish.png"),
			textures_path("icon_ap.png"),
			textures_path("icon_he.png"),
			textures_path("icon_bullet.png"),
			textures_path("cruiser.png"),
			textures_path("cruiser_damaged_1.png"),
			textures_path("cruiser_damaged_2.png"),
			textures_path("cruiser_1.png"),
			textures_path("cruiser_1_damaged_1.png"),
			textures_path("cruiser_1_damaged_2.png"),
			textures_path("player_1.png"),
			textures_path("dark_stars.png"),
			textures_path("plants.png"),
			textures_path("background_1.png"),
			textures_path("bullet_1.png"),
			textures_path("bullet_2.png"),
			textures_path("flame_1.png"),
			"",// Font atlas will be generated programmatically
			textures_path("helgedog.png"),
			textures_path("helgedog_damaged_1.png"),
			textures_path("boss_1_main_body.png"),
			textures_path("damaged_boss_1_main_body_1.png"),
			textures_path("damaged_boss_1_main_body_2.png"),
			textures_path("boss_1_module_1.png"),
			textures_path("boss_1_weapon_1.png"),
			textures_path("boss_2_main_body.png"),
			textures_path("boss_2_main_body_damaged_1.png"),
			textures_path("boss_2_main_body_damaged_2.png"),
			textures_path("boss_2_module.png"),
			textures_path("boss_2_module_damaged_1.png"),
			textures_path("boss_2_module_damaged_2.png"),
			textures_path("boss_2_spawner.png"),
			textures_path("boss_2_spawner_damaged_1.png"),
			textures_path("boss_2_spawner_damaged_2.png"),
			textures_path("boss_3_main_body.png"),
			textures_path("boss_3_main_body_damaged_1.png"),
			textures_path("boss_3_main_body_damaged_2.png"),
			textures_path("boss_3_module.png"),
			textures_path("boss_3_module_damaged_1.png"),
			textures_path("boss_3_module_damaged_2.png"),
			textures_path("explosure_1.png"),
			textures_path("explosure_2.png"),
			textures_path("explosure_3.png"),
			textures_path("shield.png"),
			textures_path("shield_damaged.png"),
			textures_path("power_up_shield.png"),
			textures_path("power_up_freeze.png"),
			textures_path("gunpoint.png"),
			textures_path("black_hole.png")
	};

	std::array<GLuint, effect_count> effects;
	// Make sure these paths remain in sync with the associated enumerators.
	const std::array<std::string, effect_count> effect_paths = {
		shader_path("coloured"),
		shader_path("egg"),
		shader_path("salmon"),
		shader_path("textured"),
		shader_path("water"),
		shader_path("scrolling_background"),
		shader_path("text"),
		shader_path("particles")};

	std::array<GLuint, geometry_count> vertex_buffers;
	std::array<GLuint, geometry_count> index_buffers;
	std::array<Mesh, geometry_count> meshes;

public:
	// Initialize the window
	bool init(GLFWwindow* window);

	template <class T>
	void bindVBOandIBO(GEOMETRY_BUFFER_ID gid, std::vector<T> vertices, std::vector<uint16_t> indices);

	void initializeGlTextures();

	void initializeGlEffects();

	void initializeGlMeshes();
	Mesh& getMesh(GEOMETRY_BUFFER_ID id) { return meshes[(int)id]; };

	void initializeGlGeometryBuffers();
	// Initialize the screen texture used as intermediate render target
	// The draw loop first renders to this texture, then it is used for the wind
	// shader
	bool initScreenTexture();

	// Destroy resources associated to one or all entities created by the system
	~RenderSystem();

	// Draw all entities
	void draw();

	// Draw text
	void drawText(Entity entity, const mat3& projection);

	// Create font atlas texture
	void createFontAtlas();

	mat3 createProjectionMatrix();

	void update_time(float elapsed_ms);
	void notifyReticleShot();

private:
	// Internal drawing functions for each entity type
	void drawTexturedMesh(Entity entity, const mat3& projection);
	void drawParticleEmitter(Entity entity, const mat3& projection);
	void drawToScreen();
	void drawReticle(vec2 mouse_pos, const mat3& projection);
	void drawSniperAimingLines(const mat3& projection);

	// Window handle
	GLFWwindow* window;
	float game_time = 0.f;

	// Screen texture handles
	GLuint frame_buffer;
	GLuint off_screen_render_buffer_color;
	GLuint off_screen_render_buffer_depth;
	
	GLuint particle_instance_vbo = 0;

	Entity screen_state_entity;
	float reticle_distance_from_center = GameConfig::DISTANCE_FROM_CENTER;
};

bool loadEffectFromFile(
	const std::string& vs_path, const std::string& fs_path, GLuint& out_program);
