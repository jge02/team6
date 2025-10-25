#include "world_init.hpp"
#include "tiny_ecs_registry.hpp"
#include "game_config.hpp"

using namespace GameConfig;

// Helper function to attach a mesh bounding box to an entity
void attachMeshBoundingBox(Entity entity, const Mesh& mesh)
{
	if (mesh.vertices.size() > 0 && mesh.vertex_indices.size() > 0)
	{
		MeshBoundingBox bbox = generateMeshBoundingBox(mesh.vertices, mesh.vertex_indices);
		registry.meshBoundingBoxes.emplace(entity, bbox);
	}
}

Entity createPlayer(RenderSystem* renderer, vec2 pos)
{
	auto entity = Entity();

	// Store a reference to the potentially re-used mesh object
	Mesh& mesh = renderer->getMesh(GEOMETRY_BUFFER_ID::SPRITE);
	registry.meshPtrs.emplace(entity, &mesh);

	// Setting initial motion values
	Motion& motion = registry.motions.emplace(entity);
	motion.position = pos;
	motion.angle = 0.f;
	motion.velocity = { 0.f, 0.f };
	motion.scale = vec2({ GameConfig::PLAYER_1_WIDTH, GameConfig::PLAYER_1_HEIGHT });

	// create an empty Player component for our character
	registry.players.emplace(entity);
	
	// Add survivable component with health
	Survivable& survivable = registry.survivables.emplace(entity);
	survivable.health = PLAYER_MAX_HEALTH;
	
	// Attach mesh bounding box for collision detection
	attachMeshBoundingBox(entity, mesh);
	
	registry.renderRequests.insert(
		entity,
		{ TEXTURE_ASSET_ID::PLAYER_1, // TEXTURE_COUNT indicates that no texture is needed
			EFFECT_ASSET_ID::TEXTURED,
			GEOMETRY_BUFFER_ID::SPRITE });

	return entity;
}

Entity createFish(RenderSystem* renderer, vec2 position)
{
	// Reserve en entity
	auto entity = Entity();

	// Store a reference to the potentially re-used mesh object
	Mesh& mesh = renderer->getMesh(GEOMETRY_BUFFER_ID::SPRITE);
	registry.meshPtrs.emplace(entity, &mesh);

	// Initialize the position, scale, and physics components
	auto& motion = registry.motions.emplace(entity);
	motion.angle = 0.f;
	motion.velocity = { 0, 50 };
	motion.position = position;

	// Setting initial values, scale is negative to make it face the opposite way
	motion.scale = vec2({ -FISH_BB_WIDTH, FISH_BB_HEIGHT });

	// Create an (empty) Bug component to be able to refer to all bug
	registry.eatables.emplace(entity);
	
	// Attach mesh bounding box for collision detection
	attachMeshBoundingBox(entity, mesh);
	
	registry.renderRequests.insert(
		entity,
		{
			TEXTURE_ASSET_ID::FISH,
			EFFECT_ASSET_ID::TEXTURED,
			GEOMETRY_BUFFER_ID::SPRITE
		});


	SpriteSheet ss;
	ss.cols = 9;      
	ss.rows = 1;
	ss.startFrame = 0;
	ss.endFrame = 8; 
	ss.fps = 12.f;
	ss.loop = true;
	ss.pingpong = false;
	ss.cur = 0;
	registry.spriteSheets.emplace(entity, ss);


	return entity;
}

Entity createCruiser(RenderSystem* renderer, vec2 position)
{
	auto entity = Entity();

	// Store a reference to the potentially re-used mesh object (the value is stored in the resource cache)
	Mesh& mesh = renderer->getMesh(GEOMETRY_BUFFER_ID::CRUISER);

	// Initialize the motion
	auto& motion = registry.motions.emplace(entity);
	motion.angle = 0.f;
	motion.velocity = { 0, 100.f };
	motion.position = position;

	// Setting initial values, scale is negative to make it face the opposite way
	motion.scale = vec2({ -CRUISER_BB_WIDTH, CRUISER_BB_HEIGHT });

	CurveMotion& curveMotion = registry.curveMotions.emplace(entity);
	curveMotion.radius = HIGHEST_CURVE_MOTION_RADIUS;

	// create an empty Cruiser component to be able to refer to all cruisers
	registry.deadlys.emplace(entity);
	
	// Add survivable component with health
	Survivable& survivable = registry.survivables.emplace(entity);
	survivable.health = CRUISER_MAX_HEALTH;
	
	// Add armor component
	registry.armors.emplace(entity);
	
	// Attach mesh bounding box for collision detection using textured mesh
	MeshBoundingBox bbox = generateMeshBoundingBox(mesh.vertices, mesh.vertex_indices);
	registry.meshBoundingBoxes.emplace(entity, bbox);
	
	registry.renderRequests.insert(
		entity,
		{
			TEXTURE_ASSET_ID::CRUISER,
			EFFECT_ASSET_ID::TEXTURED,
			GEOMETRY_BUFFER_ID::SPRITE
		});


	
	FlickerOpacity& f = registry.flickerOpacities.emplace(entity);
	f.period_ms = 1200.f;
	f.minimum_alpha = 0.15f;
	f.maximum_alpha = 1.0f;
	f.enabled = true;
	f.alpha = 1.f; 

	return entity;
}

Entity createLine(vec2 position, vec2 scale)
{
	Entity entity = Entity();

	// Store a reference to the potentially re-used mesh object (the value is stored in the resource cache)
	registry.renderRequests.insert(
		entity, {
			TEXTURE_ASSET_ID::TEXTURE_COUNT,
			EFFECT_ASSET_ID::EGG,
			GEOMETRY_BUFFER_ID::DEBUG_LINE
		});

	// Create motion
	Motion& motion = registry.motions.emplace(entity);
	motion.angle = 0.f;
	motion.velocity = { 0, 0 };
	motion.position = position;
	motion.scale = scale;

	registry.debugComponents.emplace(entity);
	return entity;
}

Entity createEgg(vec2 pos, vec2 size)
{
	auto entity = Entity();

	// Setting initial motion values
	Motion& motion = registry.motions.emplace(entity);
	motion.position = pos;
	motion.angle = 0.f;
	motion.velocity = { 0.f, 0.f };
	motion.scale = size;

	// create an empty component for our eggs
	registry.deadlys.emplace(entity);
	registry.renderRequests.insert(
		entity, {
			TEXTURE_ASSET_ID::TEXTURE_COUNT, // TEXTURE_COUNT indicates that no txture is needed
			EFFECT_ASSET_ID::EGG,
			GEOMETRY_BUFFER_ID::EGG
		});

	return entity;
}

Entity createBullet(RenderSystem* renderer, vec2 position, vec2 velocity, Entity owner)
{
	auto entity = Entity();

	// Store a reference to the potentially re-used mesh object
	Mesh& mesh = renderer->getMesh(GEOMETRY_BUFFER_ID::BULLET_1);

	// Initialize the motion
	auto& motion = registry.motions.emplace(entity);
	motion.angle = atan2f(velocity.y, velocity.x);
	motion.velocity = velocity;
	motion.position = position;
	
	// Bullet size
	motion.scale = BULLET_SIZE;

	// Create a Bullet component to identify this entity as a bullet
	Bullet& bullet = registry.bullets.emplace(entity);
	bullet.owner = owner;
	
	// Attach mesh bounding box for collision detection
	attachMeshBoundingBox(entity, mesh);

	registry.renderRequests.insert(
		entity,
		{
			TEXTURE_ASSET_ID::BULLET_1,
			EFFECT_ASSET_ID::TEXTURED,
			GEOMETRY_BUFFER_ID::BULLET_1
		});
	
	// Set bullet color
	registry.colors.insert(entity, vec3(1.f));

	return entity;
}

Entity createGunPoint(vec2 offset)
{
	auto entity = Entity();

	// Create a GunPoint component
	GunPoint& gunPoint = registry.gunPoints.emplace(entity);
	gunPoint.position = offset;
	gunPoint.angle = 0.f;

	return entity;
}


// Create a background entity that covers the entire window
Entity createBackground(RenderSystem* renderer, vec2 position, TEXTURE_ASSET_ID texture, float vertical_speed)
{
	auto entity = Entity();

	Mesh& mesh = renderer->getMesh(GEOMETRY_BUFFER_ID::SPRITE);
	registry.meshPtrs.emplace(entity, &mesh);

	Motion& motion = registry.motions.emplace(entity);
	motion.position = position;
	motion.angle = 0.f;
	motion.velocity = { 0.f, 0.f };
	motion.scale = { window_width_px, window_height_px };
	
	// Backgrounds don't need collision
	// attachMeshBoundingBox(entity, mesh);

	registry.renderRequests.insert(entity, {
		texture,
		EFFECT_ASSET_ID::SCROLLING_BACKGROUND,
		GEOMETRY_BUFFER_ID::SPRITE
		});

	ScrollSpeed scrollSpeed = { vertical_speed, 0.f };
	registry.scrollSpeeds.insert(entity, scrollSpeed);
	return entity;
}

Entity createFlame(RenderSystem* renderer, Entity parent)
{
	Entity entity;

	Mesh& mesh = renderer->getMesh(GEOMETRY_BUFFER_ID::SPRITE);
	registry.meshPtrs.emplace(entity, &mesh);

	Motion& motion = registry.motions.emplace(entity);
	motion.position = registry.motions.get(parent).position;
	motion.angle = registry.motions.get(parent).angle;
	motion.scale = vec2({ 42.f, 42.f }); 

	registry.renderRequests.insert(entity, {
		TEXTURE_ASSET_ID::FLAME_1,
		EFFECT_ASSET_ID::TEXTURED,
		GEOMETRY_BUFFER_ID::SPRITE
		});

	// set flame animation
	SpriteSheet ss;
	ss.cols = 3;
	ss.rows = 1;
	ss.startFrame = 0;
	ss.endFrame = 2;
	ss.fps = 12.f;
	ss.loop = true;
	ss.pingpong = false;
	ss.cur = 0;
	registry.spriteSheets.emplace(entity, ss);

	// attach flame on player
	Attach at;
	at.parent = parent;
	at.local_offset = vec2({ -GameConfig::PLAYER_1_WIDTH * 0.7f, 0.f }); 
	at.local_angle = 0.f;
	at.inherit_position = true;
	at.inherit_angle = true;
	at.inherit_scale = Attach::ScaleInherit::FlipXOnly; 
	at.base_scale = motion.scale; 
	registry.attaches.emplace(entity, at);

	return entity;
}


