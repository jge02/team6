#include "world_init.hpp"
#include "tiny_ecs_registry.hpp"
#include "game_config.hpp"
#include "systems/particle_system.hpp"
#include <algorithm>


using namespace GameConfig;

// Helper function to attach a mesh bounding box to an entity
void attachMeshBoundingBox(Entity entity, const Mesh& mesh, float mass = GameConfig::DFLT_MASS)
{
	if (mesh.vertices.size() > 0 && mesh.vertex_indices.size() > 0)
	{
		MeshBoundingBox bbox = generateMeshBoundingBox(mesh.vertices, mesh.vertex_indices);
		bbox.mass = mass;
		registry.meshBoundingBoxes.emplace(entity, bbox);
		registry.aabb.emplace(entity);
	}
}

Entity createPlayer(RenderSystem* renderer, vec2 pos)
{
	auto entity = Entity();

	// Store a reference to the potentially re-used mesh object
	Mesh& mesh = renderer->getMesh(GEOMETRY_BUFFER_ID::PLAYER_1);
	registry.meshPtrs.emplace(entity, &mesh);

	// Setting initial motion values
	Motion& motion = registry.motions.emplace(entity);
	motion.position = pos;
	motion.angle = 0.f;
	motion.velocity = { 0.f, 0.f };
	motion.scale = vec2({ GameConfig::PLAYER_1_WIDTH, GameConfig::PLAYER_1_HEIGHT });

	// Add invincible component
	Invincible& inv = registry.invincibles.emplace(entity);

	// create an empty Player component for our character
	registry.players.emplace(entity);
	
	// Add survivable component with health
	Survivable& survivable = registry.survivables.emplace(entity);
	survivable.max_health = PLAYER_MAX_HEALTH;
	survivable.health = PLAYER_MAX_HEALTH;


	HealthBar& hb = registry.healthBars.emplace(entity);
	hb.size = vec2({ 100.f, 8.f });             
	hb.offset = vec2({ 0.f, -PLAYER_1_HEIGHT });  
	hb.full_color = { 1.0f, 0.1f, 0.1f };
	hb.empty_color = { 1.0f, 0.1f, 0.1f };


	// Add armor component
	Armor& armor = registry.armors.emplace(entity);
	armor.thickness = PLAYER_ARMOR_THICKNESS;
	
	// Attach mesh bounding box for collision detection using textured mesh
	MeshBoundingBox bbox = generateMeshBoundingBox(mesh.vertices, mesh.vertex_indices);
	bbox.mass = PLAYER_MASS;
	registry.meshBoundingBoxes.emplace(entity, bbox);
	registry.aabb.emplace(entity);
	
	
	registry.renderRequests.insert(
		entity,
		{ TEXTURE_ASSET_ID::PLAYER_1, // TEXTURE_COUNT indicates that no texture is needed
			EFFECT_ASSET_ID::TEXTURED,
			GEOMETRY_BUFFER_ID::PLAYER_1 });

	// Set render layer for player
	registry.renderLayers.emplace(entity).layer = GameConfig::LAYER_PLAYER;

	return entity;
}


Entity createBoss(RenderSystem* renderer, vec2 pos)
{
	// --------------BOSS MAIN BODY----------------
	auto entity = Entity();

	Mesh& bodyMesh = renderer->getMesh(GEOMETRY_BUFFER_ID::BOSS_1_MAIN_BODY);
	registry.meshPtrs.emplace(entity, &bodyMesh);
	registry.renderRequests.insert(
		entity,
		{
			TEXTURE_ASSET_ID::BOSS_1_BODY,
			EFFECT_ASSET_ID::TEXTURED,
			GEOMETRY_BUFFER_ID::BOSS_1_MAIN_BODY
		}
	);

	// Motion
	Motion& motion = registry.motions.emplace(entity);
	motion.position = pos;
	motion.angle = 0.f;
	motion.velocity = { GameConfig::BOSS_SPEED_X, BOSS_SPEED_Y };
	motion.scale = vec2({ BOSS_1_WIDTH, BOSS_1_HEIGHT });

	
	registry.deadlys.emplace(entity);
	Enemy& e = registry.enemies.emplace(entity);
	e.type = EnemyType::BOSS;
	e.impact_damage = 2.f;

	Survivable& hp = registry.survivables.emplace(entity);
	hp.max_health = GameConfig::BOSS_MAX_HP;
	hp.health = GameConfig::BOSS_MAX_HP;

	HealthBar& hb = registry.healthBars.emplace(entity);
	hb.size = vec2({ 150.f, 12.f });   
	hb.offset = vec2({ 0.f, -120 }); 
	hb.full_color = { 1.0f, 0.1f, 0.1f };
	hb.empty_color = { 1.0f, 0.1f, 0.1f };

	Armor& ar = registry.armors.emplace(entity);
	ar.thickness = GameConfig::BOSS_ARMOR;

	registry.bosses.emplace(entity);

	attachMeshBoundingBox(entity, bodyMesh, BOSS_BODY_MASS);


	DamageSkins& skins = registry.damageSkins.emplace(entity);
	skins.teture_normal = TEXTURE_ASSET_ID::BOSS_1_BODY;
	skins.texture_1 = TEXTURE_ASSET_ID::BOSS_1_DAMAGED_1;   
	skins.texture_2 = TEXTURE_ASSET_ID::BOSS_1_DAMAGED_2;  
	skins.mid_threshold = 0.5f;
	skins.low_threshold = 0.25f;
	skins.stage = -1; 

	// Set render layer for boss body
	RenderLayer& bossLayer = registry.renderLayers.emplace(entity);
	bossLayer.layer = GameConfig::LAYER_BOSS_BODY;

	// --------------BOSS MODULE----------------
	for (int i = 0; i < GameConfig::BOSS_MODULE_COUNT; ++i) {
		auto mod = Entity();

		Mesh& modMesh = renderer->getMesh(GEOMETRY_BUFFER_ID::BOSS_1_MODULE_1);
		registry.meshPtrs.emplace(mod, &modMesh);
		registry.renderRequests.insert(
			mod,
			{
				TEXTURE_ASSET_ID::BOSS_1_MODULE_1, 
				EFFECT_ASSET_ID::TEXTURED,
				GEOMETRY_BUFFER_ID::BOSS_1_MODULE_1
			}
		);

		Motion& mm = registry.motions.emplace(mod);
		mm.position = pos;
		mm.angle = 0.f;
		mm.scale = vec2({ 130.f, 130.f });

		registry.deadlys.emplace(mod);
		Enemy& modEnemy = registry.enemies.emplace(mod);
		modEnemy.type = EnemyType::BOSS_MODULE;
		modEnemy.impact_damage = 2.f;
		Survivable& mhp = registry.survivables.emplace(mod);
		mhp.max_health = BOSS_MODULE_MAX_HP;
		mhp.health = BOSS_MODULE_MAX_HP;
		registry.armors.emplace(mod).thickness = BOSS_MODULE_ARMOR;

		// BossModule local position (data is in game config)
		BossModule bm;
		bm.boss = entity;                             
		bm.type = BossModuleType::Turret;            
		bm.slot = i;
		bm.local_offset = GameConfig::BOSS_MODULE_OFFSETS[i];  // local position
		bm.dmg_forward_ratio = GameConfig::DMG_TO_BOSS_WHEN_HIT_MODULE;
		registry.bossmodules.emplace(mod, bm);

		// Module flicker (breathing glow) 
		FlickerOpacity& flk = registry.flickerOpacities.emplace(mod);
		flk.period_ms = 900.f + 80.f * (i % 3);  
		flk.minimum_alpha = 0.5f;                
		flk.maximum_alpha = 1.0f;                  
		flk.enabled = true;
		flk.alpha = flk.maximum_alpha;      

		// Set render layer for boss modules
		RenderLayer& moduleLayer = registry.renderLayers.emplace(mod);
		if (i < 2) {
			moduleLayer.layer = GameConfig::LAYER_BOSS_TURRET_FRONT;
		} else {
			moduleLayer.layer = GameConfig::LAYER_BOSS_TURRET_REAR;
		}

		// Attach module on boss
		Attach at;
		at.parent = entity;
		at.local_offset = bm.local_offset;  
		at.local_angle = 0.f;
		at.inherit_position = true;
		at.inherit_angle = false;
		at.inherit_scale = Attach::ScaleInherit::None;
		at.base_scale = mm.scale;
		at.on_parent_missing = Attach::OnParentMissing::DestroyWithParent;
		registry.attaches.emplace(mod, at);

		Weapon w = WeaponPrototypes::create_weapon(ShellType::Bullet);
		w.firing_cooldown_ms = GameConfig::BOSS_1_TURRET_COOLDOWN_MS;
		w.shell_proto.shell_speed = GameConfig::BOSS_1_TURRET_SHELL_SPEED;
		registry.weapons.emplace(mod, w);

		GunPoint& gp = registry.gunPoints.emplace(mod);
		gp.position = GameConfig::BOSS_TURRET_GUNPOINT; 

		HealthBar& hb = registry.healthBars.emplace(mod);
		hb.size = vec2({ 50.f, 6.f });
		hb.offset = vec2({ 0.f, -70 });
		hb.full_color = { 1.0f, 0.1f, 0.1f };
		hb.empty_color = { 1.0f, 0.1f, 0.1f };

		attachMeshBoundingBox(mod, modMesh, BOSS_MODULE_MASS);
	}


	//--------------BOSS WEAPON-1----------------
	auto weapon = Entity();
	registry.bossMainGuns.emplace(weapon);

	Mesh& modMesh = renderer->getMesh(GEOMETRY_BUFFER_ID::BOSS_1_WEAPON_1);
	registry.meshPtrs.emplace(weapon, &modMesh);
	registry.renderRequests.insert(
		weapon,
		{
			TEXTURE_ASSET_ID::BOSS_1_WEAPON_1,
			EFFECT_ASSET_ID::TEXTURED,
			GEOMETRY_BUFFER_ID::BOSS_1_WEAPON_1
		}
	);

	registry.deadlys.emplace(weapon);
	Enemy& weaponEnemy = registry.enemies.emplace(weapon);
	weaponEnemy.type = EnemyType::BOSS_MODULE;
	weaponEnemy.display_health = false;
	weaponEnemy.impact_damage = 2.f;

	Survivable& mhp = registry.survivables.emplace(weapon);
	mhp.max_health = BOSS_MAX_HP;
	mhp.health = BOSS_MAX_HP;
	registry.armors.emplace(weapon).thickness = BOSS_MODULE_ARMOR;

	Motion& mm = registry.motions.emplace(weapon);
	mm.position = pos;
	mm.angle = 0.f;
	mm.scale = vec2({ BOSS_1_MODULE_WIDTH, BOSS_1_MODULE_HEIGHT });


	// Set render layer for boss modules
	RenderLayer& moduleLayer = registry.renderLayers.emplace(weapon);
	moduleLayer.layer = GameConfig::LAYER_BOSS_MAIN_GUN;

	BossModule bm;
	bm.boss = entity;
	bm.dmg_forward_ratio = 1.0f;
	registry.bossmodules.emplace(weapon, bm);

	// Attach module on boss
	Attach at;
	at.parent = entity;
	at.local_offset = { 0.f,  120.f };
	at.local_angle = 0.f;
	at.inherit_position = true;
	at.inherit_angle = true;
	at.inherit_scale = Attach::ScaleInherit::None;
	at.base_scale = mm.scale;
	at.on_parent_missing = Attach::OnParentMissing::DestroyWithParent;
	registry.attaches.emplace(weapon, at);

	Weapon w = WeaponPrototypes::create_weapon(ShellType::Bullet);
	w.firing_cooldown_ms = 20.f;
	registry.weapons.emplace(weapon, w);

	GunPoint& gp = registry.gunPoints.emplace(weapon);
	gp.position = GameConfig::BOSS_TURRET_GUNPOINT;

	attachMeshBoundingBox(weapon, modMesh, BOSS_MODULE_MASS);
	
	return entity;
}


Entity createBoss2(RenderSystem* renderer, vec2 pos)
{
	// ===== 1. BOSS 2 MAIN BODY =====
	auto entity = Entity();

	Mesh& bodyMesh = renderer->getMesh(GEOMETRY_BUFFER_ID::BOSS_2_MAIN_BODY);
	registry.meshPtrs.emplace(entity, &bodyMesh);
	registry.renderRequests.insert(
		entity,
		{
			TEXTURE_ASSET_ID::BOSS_2_BODY,
			EFFECT_ASSET_ID::TEXTURED,
			GEOMETRY_BUFFER_ID::BOSS_2_MAIN_BODY
		}
	);

	Motion& motion = registry.motions.emplace(entity);
	motion.position = pos;
	motion.angle = 0.f;
	motion.velocity = { GameConfig::BOSS_SPEED_X, BOSS_SPEED_Y };
	motion.scale = vec2({ BOSS_2_WIDTH, BOSS_2_HEIGHT });

	registry.deadlys.emplace(entity);
	Enemy& e = registry.enemies.emplace(entity);
	e.type = EnemyType::BOSS;
	e.impact_damage = 2.f;

	Survivable& hp = registry.survivables.emplace(entity);
	hp.max_health = GameConfig::BOSS_MAX_HP; 
	hp.health = GameConfig::BOSS_MAX_HP;

	Armor& ar = registry.armors.emplace(entity);
	ar.thickness = GameConfig::BOSS_ARMOR;

	registry.bosses.emplace(entity);

	attachMeshBoundingBox(entity, bodyMesh, BOSS_BODY_MASS);

	DamageSkins& skins = registry.damageSkins.emplace(entity);
	skins.teture_normal = TEXTURE_ASSET_ID::BOSS_2_BODY;
	skins.texture_1 = TEXTURE_ASSET_ID::BOSS_2_BODY_DAMAGED_1;
	skins.texture_2 = TEXTURE_ASSET_ID::BOSS_2_BODY_DAMAGED_2;
	skins.mid_threshold = 0.7f;
	skins.low_threshold = 0.4f;
	skins.stage = -1;

	RenderLayer& bossLayer = registry.renderLayers.emplace(entity);
	bossLayer.layer = GameConfig::LAYER_BOSS_BODY;

	// ===== 2. BOSS 2 MODULE  =====
	for (int i = 0; i < GameConfig::BOSS_2_TURRET_COUNT; ++i) {
		auto mod = Entity();

		Mesh& modMesh = renderer->getMesh(GEOMETRY_BUFFER_ID::BOSS_2_MODULE);
		registry.meshPtrs.emplace(mod, &modMesh);
		registry.renderRequests.insert(
			mod,
			{
				TEXTURE_ASSET_ID::BOSS_2_MODULE,
				EFFECT_ASSET_ID::TEXTURED,
				GEOMETRY_BUFFER_ID::BOSS_2_MODULE
			}
		);

		Motion& mm = registry.motions.emplace(mod);
		mm.position = pos;
		mm.angle = 0.f;
		mm.scale = vec2({130.f, 130.f });

		registry.deadlys.emplace(mod);
		Enemy& modEnemy = registry.enemies.emplace(mod);
		modEnemy.type = EnemyType::BOSS_MODULE;
		modEnemy.impact_damage = 2.f;

		Survivable& mhp = registry.survivables.emplace(mod);
		mhp.max_health = 3 * BOSS_MODULE_MAX_HP;
		mhp.health = 3 * BOSS_MODULE_MAX_HP;
		registry.armors.emplace(mod).thickness = BOSS_MODULE_ARMOR;

		BossModule bm;
		bm.boss = entity;
		bm.type = BossModuleType::Turret;
		bm.slot = i;
		bm.local_offset = GameConfig::BOSS_2_TURRET_OFFSETS[i];
		bm.dmg_forward_ratio = GameConfig::DMG_TO_BOSS_WHEN_HIT_MODULE;

		registry.bossmodules.emplace(mod, bm);

		// Module flicker (breathing glow) 
		FlickerOpacity& flk = registry.flickerOpacities.emplace(mod);
		flk.period_ms = 900.f + 80.f * (i % 3);
		flk.minimum_alpha = 0.5f;
		flk.maximum_alpha = 1.0f;
		flk.enabled = true;
		flk.alpha = flk.maximum_alpha;

		DamageSkins& skins = registry.damageSkins.emplace(mod);
		skins.teture_normal = TEXTURE_ASSET_ID::BOSS_2_MODULE;
		skins.texture_1 = TEXTURE_ASSET_ID::BOSS_2_MODULE_DAMAGED_1;
		skins.texture_2 = TEXTURE_ASSET_ID::BOSS_2_MODULE_DAMAGED_2;
		skins.mid_threshold = 0.7f;
		skins.low_threshold = 0.4f;
		skins.stage = -1;

		// Set render layer for boss modules
		RenderLayer& moduleLayer = registry.renderLayers.emplace(mod);
		if (i < 2) {
			moduleLayer.layer = GameConfig::LAYER_BOSS_TURRET_FRONT;
		}
		else {
			moduleLayer.layer = GameConfig::LAYER_BOSS_TURRET_REAR;
		}

		// Attach module on boss
		Attach at;
		at.parent = entity;
		at.local_offset = bm.local_offset;
		at.local_angle = 0.f;
		at.inherit_position = true;
		at.inherit_angle = false;
		at.inherit_scale = Attach::ScaleInherit::None;
		at.base_scale = mm.scale;
		at.on_parent_missing = Attach::OnParentMissing::DestroyWithParent;
		registry.attaches.emplace(mod, at);

		Weapon w = WeaponPrototypes::create_weapon(ShellType::Bullet);
		w.firing_cooldown_ms = GameConfig::BOSS_2_TURRET_COOLDOWN_MS;
		w.shell_proto.shell_speed = GameConfig::BOSS_2_TURRET_SHELL_SPEED;
		registry.weapons.emplace(mod, w);

		GunPoint& gp = registry.gunPoints.emplace(mod);
		gp.position = GameConfig::BOSS_TURRET_GUNPOINT;

		HealthBar& hb = registry.healthBars.emplace(mod);
		hb.size = vec2({ 50.f, 6.f });
		hb.offset = vec2({ 0.f, -70 });
		hb.full_color = { 1.0f, 0.1f, 0.1f };
		hb.empty_color = { 1.0f, 0.1f, 0.1f };

		attachMeshBoundingBox(mod, modMesh, BOSS_MODULE_MASS);
	}

	// ===== 3. Helldog spawmer module =====
	{
		auto gen = Entity();

		Mesh& modMesh = renderer->getMesh(GEOMETRY_BUFFER_ID::BOSS_2_SPAWNER);
		registry.meshPtrs.emplace(gen, &modMesh);
		registry.renderRequests.insert(
			gen,
			{
				TEXTURE_ASSET_ID::BOSS_2_SPAWNER,
				EFFECT_ASSET_ID::TEXTURED,
				GEOMETRY_BUFFER_ID::BOSS_2_SPAWNER
			}
		);

		Motion& mm = registry.motions.emplace(gen);
		mm.position = pos;
		mm.angle = 0.f;
		mm.scale = vec2({ 170.f, 170.f });

		registry.deadlys.emplace(gen);
		Enemy& genEnemy = registry.enemies.emplace(gen);
		genEnemy.type = EnemyType::BOSS_MODULE;
		genEnemy.impact_damage = 2.f;

		Survivable& mhp = registry.survivables.emplace(gen);
		mhp.max_health = 4 *  BOSS_MODULE_MAX_HP;
		mhp.health = 4 * BOSS_MODULE_MAX_HP;
		registry.armors.emplace(gen).thickness = BOSS_MODULE_ARMOR;

		BossModule bm;
		bm.boss = entity;
		bm.type = BossModuleType::Spawner; 
		bm.slot = 0;
		bm.local_offset = GameConfig::BOSS_2_SPAWNER_OFFSET;
		bm.dmg_forward_ratio = GameConfig::DMG_TO_BOSS_WHEN_HIT_MODULE;
		bm.spawn_enemy_type = EnemyType::HELLDOG;
		bm.spawn_cooldown_ms = GameConfig::BOSS_2_SPAWNER_COOLDOWN_MS;
		bm.spawn_timer_ms = bm.spawn_cooldown_ms * 0.5f; 
		bm.spawn_burst_count = GameConfig::BOSS_2_SPAWNER_BURST_COUNT;
		registry.bossmodules.emplace(gen, bm);

		// Set render layer for boss spawner module
		registry.renderLayers.emplace(gen).layer = GameConfig::LAYER_BOSS_SPAWNER;

		Attach at;
		at.parent = entity;
		at.local_offset = BOSS_2_SPAWNER_OFFSET;
		at.local_angle = 0.f;
		at.inherit_position = true;
		at.inherit_angle = false;
		at.inherit_scale = Attach::ScaleInherit::None;
		at.base_scale = mm.scale;
		at.on_parent_missing = Attach::OnParentMissing::DestroyWithParent;
		registry.attaches.emplace(gen, at);

		// Module flicker (breathing glow) 
		FlickerOpacity& flk = registry.flickerOpacities.emplace(gen);
		flk.period_ms = 900.f + 80.f;
		flk.minimum_alpha = 0.5f;
		flk.maximum_alpha = 1.0f;
		flk.enabled = true;
		flk.alpha = flk.maximum_alpha;

		DamageSkins& skins = registry.damageSkins.emplace(gen);
		skins.teture_normal = TEXTURE_ASSET_ID::BOSS_2_SPAWNER;
		skins.texture_1 = TEXTURE_ASSET_ID::BOSS_2_SPAWNER_DAMAGED_1;
		skins.texture_2 = TEXTURE_ASSET_ID::BOSS_2_SPAWNER_DAMAGED_2;
		skins.mid_threshold = 0.7f;
		skins.low_threshold = 0.4f;
		skins.stage = -1;

		HealthBar& hb = registry.healthBars.emplace(gen);
		hb.size = vec2({ 50.f, 6.f });
		hb.offset = vec2({ 0.f, -70 });
		hb.full_color = { 1.0f, 0.1f, 0.1f };
		hb.empty_color = { 1.0f, 0.1f, 0.1f };

		attachMeshBoundingBox(gen, modMesh, BOSS_MODULE_MASS);
	}

	return entity;
}



Entity createPowerUp_Health(RenderSystem* renderer, vec2 position)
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
	
	// Shrink the bounding box
	if (registry.meshBoundingBoxes.has(entity)) {
		MeshBoundingBox& bbox = registry.meshBoundingBoxes.get(entity);
		float shrink_factor = 0.8f; // Shrink factor
		for (Edge& edge : bbox.edges) {
			edge.vertices.first *= shrink_factor;
			edge.vertices.second *= shrink_factor;
		}
	}
	
	registry.renderRequests.insert(
		entity,
		{
			TEXTURE_ASSET_ID::FISH,
			EFFECT_ASSET_ID::TEXTURED,
			GEOMETRY_BUFFER_ID::SPRITE
		});


	SpriteSheet ss;
	ss.cols = 2;      
	ss.rows = 3;
	ss.startFrame = 0;
	ss.endFrame = 5; 
	ss.fps = 12.f;
	ss.loop = true;
	ss.pingpong = false;
	ss.cur = 0;
	registry.spriteSheets.emplace(entity, ss);


	// Add PowerUp component
	PowerUp& powerup = registry.powerUps.emplace(entity);
	powerup.type = PowerUpType::HEALTH_UP;   // or DAMAGE_UP / NUKE
	powerup.collected = false;

	registry.renderLayers.emplace(entity).layer = GameConfig::LAYER_POWERUP;

	return entity;
}

Entity createBoss3(RenderSystem* renderer, vec2 pos)
{
	// ===== 1. BOSS 3 MAIN BODY =====
	auto entity = Entity();

	Mesh& bodyMesh = renderer->getMesh(GEOMETRY_BUFFER_ID::BOSS_3_MAIN_BODY);
	registry.meshPtrs.emplace(entity, &bodyMesh);
	registry.renderRequests.insert(
		entity,
		{
			TEXTURE_ASSET_ID::BOSS_3_BODY,
			EFFECT_ASSET_ID::TEXTURED,
			GEOMETRY_BUFFER_ID::BOSS_3_MAIN_BODY
		}
	);

	Motion& motion = registry.motions.emplace(entity);
	motion.position = pos;
	motion.angle = 0.f;
	motion.velocity = { GameConfig::BOSS_SPEED_X, BOSS_SPEED_Y };
	motion.scale = vec2({ BOSS_3_WIDTH, BOSS_3_HEIGHT });

	registry.deadlys.emplace(entity);
	Enemy& e = registry.enemies.emplace(entity);
	e.type = EnemyType::BOSS;
	e.impact_damage = 0.f;

	Survivable& hp = registry.survivables.emplace(entity);
	hp.max_health = GameConfig::BOSS_MAX_HP;  
	hp.health = GameConfig::BOSS_MAX_HP;

	Armor& ar = registry.armors.emplace(entity);
	ar.thickness = GameConfig::BOSS_ARMOR;

	Boss& boss_tag = registry.bosses.emplace(entity);
	boss_tag.can_spawn_black_holes = true; // boss 3 can spawn black holes

	attachMeshBoundingBox(entity, bodyMesh, BOSS_BODY_MASS);

	DamageSkins& skins = registry.damageSkins.emplace(entity);
	skins.teture_normal = TEXTURE_ASSET_ID::BOSS_3_BODY;
	skins.texture_1 = TEXTURE_ASSET_ID::BOSS_3_BODY_DAMAGED_1;
	skins.texture_2 = TEXTURE_ASSET_ID::BOSS_3_BODY_DAMAGED_2;
	skins.mid_threshold = 0.7f;
	skins.low_threshold = 0.4f;
	skins.stage = -1;

	RenderLayer& bossLayer = registry.renderLayers.emplace(entity);
	bossLayer.layer = GameConfig::LAYER_BOSS_BODY;

	for (int i = 0; i < GameConfig::BOSS_3_TURRET_COUNT; ++i) {
		auto mod = Entity();

		Mesh& modMesh = renderer->getMesh(GEOMETRY_BUFFER_ID::BOSS_3_MODULE);
		registry.meshPtrs.emplace(mod, &modMesh);
		registry.renderRequests.insert(
			mod,
			{
				TEXTURE_ASSET_ID::BOSS_3_MODULE,
				EFFECT_ASSET_ID::TEXTURED,
				GEOMETRY_BUFFER_ID::BOSS_3_MODULE
			}
		);

		Motion& mm = registry.motions.emplace(mod);
		mm.position = pos;
		mm.angle = 0.f;
		mm.scale = vec2({ 60.f, 130.f });

		registry.deadlys.emplace(mod);

		Enemy& modEnemy = registry.enemies.emplace(mod);
		modEnemy.type = EnemyType::BOSS_MODULE;
		modEnemy.impact_damage = 2.f;

		Survivable& mhp = registry.survivables.emplace(mod);
		mhp.max_health = 3 * BOSS_MODULE_MAX_HP;
		mhp.health = 3 * BOSS_MODULE_MAX_HP;
		registry.armors.emplace(mod).thickness = BOSS_MODULE_ARMOR;

		BossModule bm;
		bm.boss = entity;
		bm.type = BossModuleType::Turret;
		bm.slot = i;
		bm.local_offset = GameConfig::BOSS_3_MODULE_OFFSETS[i];
		bm.dmg_forward_ratio = GameConfig::DMG_TO_BOSS_WHEN_HIT_MODULE;

		registry.bossmodules.emplace(mod, bm);

		// Module flicker (breathing glow) 
		FlickerOpacity& flk = registry.flickerOpacities.emplace(mod);
		flk.period_ms = 900.f + 80.f * (i % 3);
		flk.minimum_alpha = 0.5f;
		flk.maximum_alpha = 1.0f;
		flk.enabled = true;
		flk.alpha = flk.maximum_alpha;

		DamageSkins& skins = registry.damageSkins.emplace(mod);
		skins.teture_normal = TEXTURE_ASSET_ID::BOSS_3_MODULE;
		skins.texture_1 = TEXTURE_ASSET_ID::BOSS_3_MODULE_DAMAGED_1;
		skins.texture_2 = TEXTURE_ASSET_ID::BOSS_3_MODULE_DAMAGED_2;
		skins.mid_threshold = 0.7f;
		skins.low_threshold = 0.4f;
		skins.stage = -1;

		// Set render layer for boss modules
		RenderLayer& moduleLayer = registry.renderLayers.emplace(mod);
		if (i < 2) {
			moduleLayer.layer = GameConfig::LAYER_BOSS_TURRET_FRONT;
		}
		else {
			moduleLayer.layer = GameConfig::LAYER_BOSS_TURRET_REAR;
		}

		// Attach module on boss
		Attach at;
		at.parent = entity;
		at.local_offset = bm.local_offset;
		at.local_angle = 0.f;
		at.inherit_position = true;
		at.inherit_angle = false;
		at.inherit_scale = Attach::ScaleInherit::None;
		at.base_scale = mm.scale;
		at.on_parent_missing = Attach::OnParentMissing::DestroyWithParent;
		registry.attaches.emplace(mod, at);

		Weapon w = WeaponPrototypes::create_weapon(ShellType::Bullet);
		w.firing_cooldown_ms = GameConfig::BOSS_3_TURRET_COOLDOWN_MS;
		w.shell_proto.shell_speed = GameConfig::BOSS_3_TURRET_SHELL_SPEED;
		registry.weapons.emplace(mod, w);

		GunPoint& gp = registry.gunPoints.emplace(mod);
		gp.position = GameConfig::BOSS_TURRET_GUNPOINT;

		HealthBar& hb = registry.healthBars.emplace(mod);
		hb.size = vec2({ 50.f, 6.f });
		hb.offset = vec2({ 0.f, -70 });
		hb.full_color = { 1.0f, 0.1f, 0.1f };
		hb.empty_color = { 1.0f, 0.1f, 0.1f };

		attachMeshBoundingBox(mod, modMesh, BOSS_MODULE_MASS);
	}

	return entity;
}


Entity createPowerUp_Shield(RenderSystem* renderer, vec2 position)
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

	// Shrink the bounding box
	if (registry.meshBoundingBoxes.has(entity)) {
		MeshBoundingBox& bbox = registry.meshBoundingBoxes.get(entity);
		float shrink_factor = 0.8f; // Shrink factor
		for (Edge& edge : bbox.edges) {
			edge.vertices.first *= shrink_factor;
			edge.vertices.second *= shrink_factor;
		}
	}

	registry.renderRequests.insert(
		entity,
		{
			TEXTURE_ASSET_ID::POWER_UP_SHIELD,
			EFFECT_ASSET_ID::TEXTURED,
			GEOMETRY_BUFFER_ID::SPRITE
		});

	// Add PowerUp component
	PowerUp& powerup = registry.powerUps.emplace(entity);
	powerup.type = PowerUpType::SHIELD;   // or DAMAGE_UP / NUKE
	powerup.collected = false;

	registry.renderLayers.emplace(entity).layer = GameConfig::LAYER_POWERUP;

	return entity;
}

Entity createPowerUp_Freeze(RenderSystem* renderer, vec2 position)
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

	// Shrink the bounding box
	if (registry.meshBoundingBoxes.has(entity)) {
		MeshBoundingBox& bbox = registry.meshBoundingBoxes.get(entity);
		float shrink_factor = 0.8f; // Shrink factor
		for (Edge& edge : bbox.edges) {
			edge.vertices.first *= shrink_factor;
			edge.vertices.second *= shrink_factor;
		}
	}

	registry.renderRequests.insert(
		entity,
		{
			TEXTURE_ASSET_ID::POWER_UP_FREEZE,
			EFFECT_ASSET_ID::TEXTURED,
			GEOMETRY_BUFFER_ID::SPRITE
		});

	// Add PowerUp component
	PowerUp& powerup = registry.powerUps.emplace(entity);
	powerup.type = PowerUpType::FREEZE;
	powerup.collected = false;

	registry.renderLayers.emplace(entity).layer = GameConfig::LAYER_POWERUP;

	return entity;
}

Entity createPowerUp_GunPoint(RenderSystem* renderer, vec2 position)
{
	// Reserve en entity
	auto entity = Entity();

	// Store a reference to the potentially re-used mesh object
	Mesh& mesh = renderer->getMesh(GEOMETRY_BUFFER_ID::SPRITE);
	registry.meshPtrs.emplace(entity, &mesh);

	// Initialize the position, scale, and physics components
	auto& motion = registry.motions.emplace(entity);
	// motion.angle = M_PI/2;
	motion.velocity = { 0, 50 };
	motion.position = position;

	// Setting initial values, scale is negative to make it face the opposite way
	motion.scale = vec2({ FISH_BB_WIDTH, FISH_BB_HEIGHT });

	registry.eatables.emplace(entity);

	attachMeshBoundingBox(entity, mesh);

	if (registry.meshBoundingBoxes.has(entity)) {
		MeshBoundingBox& bbox = registry.meshBoundingBoxes.get(entity);
		float shrink_factor = 0.8f;
		for (Edge& edge : bbox.edges) {
			edge.vertices.first *= shrink_factor;
			edge.vertices.second *= shrink_factor;
		}
	}

	registry.renderRequests.insert(
		entity,
		{
			TEXTURE_ASSET_ID::POWER_UP_GUNPOINT,
			EFFECT_ASSET_ID::TEXTURED,
			GEOMETRY_BUFFER_ID::SPRITE
		});

	PowerUp& powerup = registry.powerUps.emplace(entity);
	powerup.type = PowerUpType::GUNPOINT;
	powerup.collected = false;

	registry.renderLayers.emplace(entity).layer = GameConfig::LAYER_POWERUP;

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
	motion.absolute_velocity = CRUISER_MOVE_SPEED;

	// Setting initial values, scale is negative to make it face the opposite way
	motion.scale = vec2({ -CRUISER_BB_WIDTH, CRUISER_BB_HEIGHT });

	CurveMotion& curveMotion = registry.curveMotions.emplace(entity);
	curveMotion.radius = HIGHEST_CURVE_MOTION_RADIUS;

	// create an empty Cruiser component to be able to refer to all cruisers
	registry.deadlys.emplace(entity);
	

	//Enemy (identity and behavior tags) 
	Enemy& enemy = registry.enemies.emplace(entity);
	enemy.type = EnemyType::CRUISER;
	enemy.impact_damage = CRUISER_IMPACT_DAMAGE; // Collision damage
	enemy.has_weapon = true; // Ramming-type enemy has no weapon


	// Add survivable component with health
	Survivable& survivable = registry.survivables.emplace(entity);
	survivable.max_health = CRUISER_MAX_HEALTH;
	survivable.health = CRUISER_MAX_HEALTH;
	
	// Add armor component
	Armor& armor = registry.armors.emplace(entity);
	armor.thickness = CRUISER_ARMOR_THICKNESS;
	
	// Attach mesh bounding box for collision detection using textured mesh
	MeshBoundingBox bbox = generateMeshBoundingBox(mesh.vertices, mesh.vertex_indices);
	bbox.mass = ENEMY_MASS;
	registry.meshBoundingBoxes.emplace(entity, bbox);
	registry.aabb.emplace(entity);
	
	registry.renderRequests.insert(
		entity,
		{
			TEXTURE_ASSET_ID::CRUISER,
			EFFECT_ASSET_ID::TEXTURED,
			GEOMETRY_BUFFER_ID::CRUISER
		});

	// Set render layer for enemies
	registry.renderLayers.emplace(entity).layer = GameConfig::LAYER_ENEMIES;


	AIComponent ai = AIPrototypes::create_ai(EnemyType::CRUISER);
	registry.aiComponents.emplace(entity, ai);

	DamageSkins& skins = registry.damageSkins.emplace(entity);
	skins.teture_normal = TEXTURE_ASSET_ID::CRUISER;
	skins.texture_1 = TEXTURE_ASSET_ID::CRUISER_DAMAGED_1;
	skins.texture_2 = TEXTURE_ASSET_ID::CRUISER_DAMAGED_2;
	skins.mid_threshold = 0.8f;
	skins.low_threshold = 0.5f;
	skins.stage = -1;

	HealthBar& hb = registry.healthBars.emplace(entity);
	hb.size = vec2({ 80.f, 8.f });
	hb.offset = vec2({ 0.f, -80 });
	hb.full_color = { 1.0f, 0.1f, 0.1f };
	hb.empty_color = { 1.0f, 0.1f, 0.1f };

	return entity;
}

Entity createHellDog(RenderSystem* renderer, vec2 position)
{
	auto entity = Entity();

	// Mesh
	Mesh& mesh = renderer->getMesh(GEOMETRY_BUFFER_ID::HELLDOG);
	registry.meshPtrs.emplace(entity, &mesh);

	// Motion 
	Motion& motion = registry.motions.emplace(entity);
	motion.angle = 0.f;
	motion.velocity = { 0.f, 60.f };
	motion.position = position;
	motion.scale = vec2({ -FISH_BB_WIDTH, FISH_BB_HEIGHT });
	motion.absolute_velocity = HELLDOG_MOVE_SPEED;


	registry.deadlys.emplace(entity);

	// Curve motion  
	CurveMotion& curveMotion = registry.curveMotions.emplace(entity);
	curveMotion.radius = LOWEST_CURVE_MOTION_RADIUS;

	//Enemy 
	Enemy& enemy = registry.enemies.emplace(entity);
	enemy.type = EnemyType::HELLDOG;
	enemy.impact_damage = HELLDOG_IMPACT_DAMAGE; // Collision damage
	enemy.has_weapon = false; // Ramming-type enemy has no weapon

	//Survivable (health)
	Survivable& survivable = registry.survivables.emplace(entity);
	survivable.max_health = HELLDOG_MAX_HEALTH;
	survivable.health = HELLDOG_MAX_HEALTH;

	// AI Component (data-driven initialization)
	AIComponent ai = AIPrototypes::create_ai(EnemyType::HELLDOG);
	registry.aiComponents.emplace(entity, ai);

	// Mesh Bounding Box (for collision detection)
	MeshBoundingBox bbox = generateMeshBoundingBox(mesh.vertices, mesh.vertex_indices);
	bbox.mass = ENEMY_MASS;
	registry.meshBoundingBoxes.emplace(entity, bbox);
	registry.aabb.emplace(entity);

	//  Render Request 
	registry.renderRequests.insert(
		entity,
		{
			TEXTURE_ASSET_ID::HELLDOG,
			EFFECT_ASSET_ID::TEXTURED,
			GEOMETRY_BUFFER_ID::HELLDOG
		});

	// Set render layer for enemies
	registry.renderLayers.emplace(entity).layer = GameConfig::LAYER_ENEMIES;

	HealthBar& hb = registry.healthBars.emplace(entity);
	hb.size = vec2({ 80.f, 8.f });
	hb.offset = vec2({ 0.f, -80 });
	hb.full_color = { 1.0f, 0.1f, 0.1f };
	hb.empty_color = { 1.0f, 0.1f, 0.1f };

	DamageSkins& skins = registry.damageSkins.emplace(entity);
	skins.teture_normal = TEXTURE_ASSET_ID::HELLDOG;
	skins.texture_1 = TEXTURE_ASSET_ID::HELLDOG_DAMAGED_1;
	skins.texture_2 = TEXTURE_ASSET_ID::HELLDOG_DAMAGED_1;
	skins.mid_threshold = 0.8f;
	skins.low_threshold = 0.5f;
	skins.stage = -1;

	return entity;
}

Entity createCruiser_1(RenderSystem* renderer, vec2 position)
{
	auto entity = Entity();

	// Store a reference to the potentially re-used mesh object (the value is stored in the resource cache)
	Mesh& mesh = renderer->getMesh(GEOMETRY_BUFFER_ID::CRUISER_1);

	// Initialize the motion
	auto& motion = registry.motions.emplace(entity);
	motion.angle = 0.f;
	motion.velocity = { 0, CRUISER_1_MOVE_SPEED };
	motion.position = position;
	motion.absolute_velocity = CRUISER_1_MOVE_SPEED;

	// Setting initial values, scale is negative to make it face the opposite way
	motion.scale = vec2({ -CRUISER_BB_WIDTH, CRUISER_BB_HEIGHT });

	CurveMotion& curveMotion = registry.curveMotions.emplace(entity);
	curveMotion.radius = HIGHEST_CURVE_MOTION_RADIUS;

	// create an empty Cruiser component to be able to refer to all cruisers
	registry.deadlys.emplace(entity);

	//Enemy (identity and behavior tags) 
	Enemy& enemy = registry.enemies.emplace(entity);
	enemy.type = EnemyType::CRUISER;
	enemy.impact_damage = CRUISER_IMPACT_DAMAGE; // Collision damage
	enemy.has_weapon = true; // Ramming-type enemy has no weapon

	// Add survivable component with health
	Survivable& survivable = registry.survivables.emplace(entity);
	survivable.max_health = CRUISER_MAX_HEALTH;
	survivable.health = CRUISER_MAX_HEALTH;

	// Add armor component
	Armor& armor = registry.armors.emplace(entity);
	armor.thickness = CRUISER_ARMOR_THICKNESS;

	// Attach mesh bounding box for collision detection using textured mesh
	MeshBoundingBox bbox = generateMeshBoundingBox(mesh.vertices, mesh.vertex_indices);
	bbox.mass = ENEMY_MASS;
	registry.meshBoundingBoxes.emplace(entity, bbox);
	registry.aabb.emplace(entity);

	registry.renderRequests.insert(
		entity,
		{
			TEXTURE_ASSET_ID::CRUISER_1,
			EFFECT_ASSET_ID::TEXTURED,
			GEOMETRY_BUFFER_ID::CRUISER_1
		});

	// Set render layer for enemies
	registry.renderLayers.emplace(entity).layer = GameConfig::LAYER_ENEMIES;


	AIComponent ai = AIPrototypes::create_ai(EnemyType::CRUISER);
	registry.aiComponents.emplace(entity, ai);

	DamageSkins& skins = registry.damageSkins.emplace(entity);
	skins.teture_normal = TEXTURE_ASSET_ID::CRUISER_1;
	skins.texture_1 = TEXTURE_ASSET_ID::CRUISER_1_DAMAGED_1;
	skins.texture_2 = TEXTURE_ASSET_ID::CRUISER_1_DAMAGED_2;
	skins.mid_threshold = 0.8f;
	skins.low_threshold = 0.5f;
	skins.stage = -1;

	HealthBar& hb = registry.healthBars.emplace(entity);
	hb.size = vec2({ 80.f, 8.f });
	hb.offset = vec2({ 0.f, -80 });
	hb.full_color = { 1.0f, 0.1f, 0.1f };
	hb.empty_color = { 1.0f, 0.1f, 0.1f };

	return entity;
}




Entity createLine(vec2 position, vec2 scale, vec3 color)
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

	registry.colors.insert(entity, color);

	registry.debugComponents.emplace(entity);
	return entity;
}

void drawAABB(vec2 min_corner, vec2 max_corner, vec3 color)
{
	// Draw the four edges of the AABB rectangle
	vec2 top_left = min_corner;
	vec2 top_right = vec2(max_corner.x, min_corner.y);
	vec2 bottom_left = vec2(min_corner.x, max_corner.y);
	vec2 bottom_right = max_corner;
	
	// top
	vec2 top_center = (top_left + top_right) * 0.5f;
	vec2 top_scale = vec2(max_corner.x - min_corner.x, 2.f); // 2 px thick
	Entity line1 = createLine(top_center, top_scale, color);

	// right
	vec2 right_center = (top_right + bottom_right) * 0.5f;
	vec2 right_scale = vec2(2.f, max_corner.y - min_corner.y); // 2 px thick
	Entity line2 = createLine(right_center, right_scale, color);
	
	// bottom
	vec2 bottom_center = (bottom_left + bottom_right) * 0.5f;
	vec2 bottom_scale = vec2(max_corner.x - min_corner.x, 2.f); // 2 px thick
	Entity line3 = createLine(bottom_center, bottom_scale, color);
	
	// left
	vec2 left_center = (top_left + bottom_left) * 0.5f;
	vec2 left_scale = vec2(2.f, max_corner.y - min_corner.y); // 2 px thick
	Entity line4 = createLine(left_center, left_scale, color);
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

Entity createShell(RenderSystem* renderer, vec2 position, vec2 velocity, Entity owner, const Weapon& weapon)
{
	auto entity = Entity();

	// Store a reference to the potentially re-used mesh object
	Mesh& mesh = renderer->getMesh(GEOMETRY_BUFFER_ID::BULLET_1);

	// Initialize the motion
	auto& motion = registry.motions.emplace(entity);
	motion.angle = atan2f(velocity.y, velocity.x);
	motion.velocity = velocity;
	motion.position = position;
	
	// Shell size
	motion.scale = weapon.shell_proto.shell_size;

	// Create a Shell component by instanciating (struct copy) the weapon's shell prototype
	Shell& shell = registry.shells.emplace(entity);
	shell = weapon.shell_proto;  // Copy
	shell.owner = owner;
	shell.last_ricochet_entity = Entity();  // Init ricochet record
	shell.last_ricochet_edge_index = -1;
	
	// Attach mesh bounding box for collision detection
	attachMeshBoundingBox(entity, mesh, SHELL_MASS);

	registry.renderRequests.insert(
		entity,
		{
			TEXTURE_ASSET_ID::BULLET_1,
			EFFECT_ASSET_ID::TEXTURED,
			GEOMETRY_BUFFER_ID::BULLET_1
		});

	// Set render layer for shells
	registry.renderLayers.emplace(entity).layer = GameConfig::LAYER_SHELLS;
	
	// Set shell color based on owner and type
	vec3 shell_color;
	
	if (registry.enemies.has(owner)) {
		shell_color = ENEMY_SHELL_COLOR;
	} else {
		switch (weapon.shell_proto.type) {
			case ShellType::AP:
				shell_color = AP_SHELL_COLOR;
				break;
			case ShellType::HE:
				shell_color = HE_SHELL_COLOR;
				break;
			case ShellType::Bullet:
				shell_color = BULLET_SHELL_COLOR;
				break;
			default:
				shell_color = vec3(1.0f, 1.0f, 1.0f);
		}
	}
	registry.colors.insert(entity, shell_color);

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

Entity createExplosion_1(RenderSystem* renderer, vec2 pos)
{
	auto e = Entity();

	// Mesh (sprite)
	Mesh& mesh = renderer->getMesh(GEOMETRY_BUFFER_ID::SPRITE);
	registry.meshPtrs.emplace(e, &mesh);

	// Motion
	Motion& m = registry.motions.emplace(e);
	m.position = pos;
	m.scale = { 140.f, 140.f }; // 

	registry.renderRequests.insert(e, {
		TEXTURE_ASSET_ID::EXPLOUSURE_1,
		EFFECT_ASSET_ID::TEXTURED,
		GEOMETRY_BUFFER_ID::SPRITE
		});

	// Set render layer for effects
	registry.renderLayers.emplace(e).layer = GameConfig::LAYER_EFFECTS;


	// set flame animation
	SpriteSheet ss;
	ss.cols = 4;
	ss.rows = 3;
	ss.startFrame = 0;
	ss.endFrame = 11;
	ss.fps = 12.f;
	ss.loop = false;
	ss.pingpong = false;
	ss.cur = 0;

	registry.spriteSheets.emplace(e, ss);

	SubtextureUV uv;
	uv.uvScale = { 1.f / ss.cols, 1.f / ss.rows };
	int f = ss.cur;                        
	int cx = f % ss.cols;
	int cy = f / ss.cols;
	int row_gl = (ss.rows - 1) - cy;
	uv.uvOffset = { cx * uv.uvScale.x, row_gl * uv.uvScale.y };


	registry.subtextureUVs.emplace(e, uv);
	registry.destroyOnAnimEnd.emplace(e);

	return e;
}


Entity createExplosion_2(RenderSystem* renderer, vec2 pos)
{
	auto e = Entity();

	// Mesh SPRITE
	Mesh& mesh = renderer->getMesh(GEOMETRY_BUFFER_ID::SPRITE);
	registry.meshPtrs.emplace(e, &mesh);

	// Motion
	Motion& m = registry.motions.emplace(e);
	m.position = pos;
	m.scale = { 220.f, 220.f }; // 

	registry.renderRequests.insert(e, {
		TEXTURE_ASSET_ID::EXPLOUSURE_2,
		EFFECT_ASSET_ID::TEXTURED,
		GEOMETRY_BUFFER_ID::SPRITE
		});

	// Set render layer for effects
	registry.renderLayers.emplace(e).layer = GameConfig::LAYER_EFFECTS;


	// set flame animation
	SpriteSheet ss;
	ss.cols = 4;
	ss.rows = 4;
	ss.startFrame = 0;
	ss.endFrame = 15;
	ss.fps = 16.f;
	ss.loop = false;
	ss.pingpong = false;
	ss.cur = 0;
	registry.spriteSheets.emplace(e, ss);

	SubtextureUV uv;
	uv.uvScale = { 1.f / ss.cols, 1.f / ss.rows };
	int f = ss.cur;
	int cx = f % ss.cols;
	int cy = f / ss.cols;
	int row_gl = (ss.rows - 1) - cy;
	uv.uvOffset = { cx * uv.uvScale.x, row_gl * uv.uvScale.y };

	registry.subtextureUVs.emplace(e, uv);

	registry.destroyOnAnimEnd.emplace(e);

	return e;
}


Entity createExplosion_3(RenderSystem* renderer, vec2 pos)
{
	auto e = Entity();

	// Mesh SPRITE
	Mesh& mesh = renderer->getMesh(GEOMETRY_BUFFER_ID::SPRITE);
	registry.meshPtrs.emplace(e, &mesh);

	// Motion
	Motion& m = registry.motions.emplace(e);
	m.position = pos;
	m.scale = { 400.f, 300.f }; // 

	registry.renderRequests.insert(e, {
		TEXTURE_ASSET_ID::EXPLOUSURE_3,
		EFFECT_ASSET_ID::TEXTURED,
		GEOMETRY_BUFFER_ID::SPRITE
		});

	// Set render layer for effects
	registry.renderLayers.emplace(e).layer = GameConfig::LAYER_EFFECTS;


	// set flame animation
	SpriteSheet ss;
	ss.cols = 5;
	ss.rows = 4;
	ss.startFrame = 0;
	ss.endFrame = 19;
	ss.fps = 19.f;
	ss.loop = false;
	ss.pingpong = false;
	ss.cur = 0;
	registry.spriteSheets.emplace(e, ss);

	SubtextureUV uv;
	uv.uvScale = { 1.f / ss.cols, 1.f / ss.rows };
	int f = ss.cur;
	int cx = f % ss.cols;
	int cy = f / ss.cols;
	int row_gl = (ss.rows - 1) - cy;
	uv.uvOffset = { cx * uv.uvScale.x, row_gl * uv.uvScale.y };

	registry.subtextureUVs.emplace(e, uv);

	registry.destroyOnAnimEnd.emplace(e);

	return e;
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

	// Set render layer for background
	registry.renderLayers.emplace(entity).layer = GameConfig::LAYER_BACKGROUND;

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

	// Set render layer for flame
	registry.renderLayers.emplace(entity).layer = GameConfig::LAYER_PLAYER;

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
Entity createParticleEmitter(RenderSystem* renderer, Entity parent, ParticleEmitterPreset preset, vec2 local_offset)
{
	Entity entity;

	Mesh& mesh = renderer->getMesh(GEOMETRY_BUFFER_ID::SPRITE);
	registry.meshPtrs.emplace(entity, &mesh);

	Motion& motion = registry.motions.emplace(entity);
	if (registry.motions.has(parent))
		motion.position = registry.motions.get(parent).position + local_offset;
	else
		motion.position = local_offset;
	motion.scale = vec2({ 16.f, 16.f });
	motion.angle = 0.f;
	motion.velocity = { 0.f, 0.f };

	RenderRequest request;
	request.used_effect = EFFECT_ASSET_ID::PARTICLE;
	request.used_geometry = GEOMETRY_BUFFER_ID::SPRITE;
	registry.renderRequests.insert(entity, request);

	ParticleEmitter emitter;
	emitter.owner = parent;
	emitter.local_offset = local_offset;
	emitter.enabled = false;
	ParticleSystem::applyPreset(emitter, preset);
	registry.particleEmitters.insert(entity, emitter);

	RenderLayer layer;
	layer.layer = GameConfig::LAYER_EFFECTS;
	registry.renderLayers.insert(entity, layer);

	Attach attach;
	attach.parent = parent;
	attach.local_offset = local_offset;
	attach.local_angle = 0.f;
	attach.inherit_position = true;
	attach.inherit_angle = true;
	attach.on_parent_missing = Attach::OnParentMissing::DestroyWithParent;
	registry.attaches.emplace(entity, attach);

	return entity;
}
                         
Entity createBlackHole(RenderSystem* renderer, vec2 position, float strength)
{
	Entity entity;

	Mesh& mesh = renderer->getMesh(GEOMETRY_BUFFER_ID::SPRITE);
	registry.meshPtrs.emplace(entity, &mesh);

	Motion& motion = registry.motions.emplace(entity);
	float half_size = GameConfig::BLACK_HOLE_RADIUS * 0.5f;
	vec2 clamped_pos = position;
	clamped_pos.x = std::max(half_size, std::min(window_width_px - half_size, clamped_pos.x));
	clamped_pos.y = std::max(half_size, std::min(window_height_px - half_size, clamped_pos.y));
	motion.position = clamped_pos;
	motion.scale = vec2({ -(GameConfig::BLACK_HOLE_RADIUS), GameConfig::BLACK_HOLE_RADIUS });
	motion.angle = 0.f;
	motion.velocity = { 0.f, 0.f };

	registry.renderRequests.insert(entity, {
		TEXTURE_ASSET_ID::BLACK_HOLE,
		EFFECT_ASSET_ID::TEXTURED,
		GEOMETRY_BUFFER_ID::SPRITE
	});

	RenderLayer layer;
	layer.layer = GameConfig::LAYER_BLACKHOLE    ;                
	registry.renderLayers.insert(entity, layer);

	BlackHole& black_hole = registry.blackHoles.emplace(entity);
	black_hole.strength = strength;
	black_hole.radius = GameConfig::BLACK_HOLE_RADIUS; // Main pull size
	black_hole.drift_radius = GameConfig::BLACK_HOLE_DRIFT_RADIUS;
	black_hole.duration_ms = GameConfig::BLACK_HOLE_DURATION_MS;
	black_hole.damage_radius_factor = GameConfig::BLACK_HOLE_DAMAGE_RADIUS_RATIO; // Portion of the pull zone that deals damage
	black_hole.damage_radius = black_hole.radius * black_hole.damage_radius_factor;
	black_hole.base_scale = motion.scale;
	black_hole.base_particle_rate = GameConfig::BLACK_HOLE_PARTICLE_RATE;
	black_hole.base_particle_start_size = GameConfig::BLACK_HOLE_PARTICLE_START_SIZE;
	black_hole.base_particle_end_size = GameConfig::BLACK_HOLE_PARTICLE_END_SIZE;
	black_hole.base_particle_min_speed = GameConfig::BLACK_HOLE_PARTICLE_MIN_SPEED;
	black_hole.base_particle_max_speed = GameConfig::BLACK_HOLE_PARTICLE_MAX_SPEED;
	black_hole.base_particle_start_alpha = GameConfig::BLACK_HOLE_PARTICLE_START_ALPHA;
	black_hole.base_particle_end_alpha = GameConfig::BLACK_HOLE_PARTICLE_END_ALPHA;
	black_hole.particle_spawn_radius_factor = GameConfig::BLACK_HOLE_PARTICLE_SPAWN_RADIUS_RATIO; // Controls the size of the particle ring
	black_hole.visual_radius_factor = 1.f;

	Entity emitter = createParticleEmitter(renderer, entity, ParticleEmitterPreset::BlackHoleSingularity);
	if (registry.particleEmitters.has(emitter)) {
		ParticleEmitter& emitter_comp = registry.particleEmitters.get(emitter);
		emitter_comp.enabled = true;
		emitter_comp.owner = entity;
	}
	black_hole.particle_emitter = emitter;
	
	return entity;
}

Entity createShield(RenderSystem* renderer, Entity parent)
{
	Entity entity;

	Mesh& mesh = renderer->getMesh(GEOMETRY_BUFFER_ID::SHIELD);
	registry.meshPtrs.emplace(entity, &mesh);

	Motion& motion = registry.motions.emplace(entity);
	motion.position = registry.motions.get(parent).position;
	motion.angle = registry.motions.get(parent).angle;
	motion.scale = vec2({
		GameConfig::PLAYER_1_WIDTH * GameConfig::PLAYER_SHIELD_SCALE_FACTOR,
		GameConfig::PLAYER_1_WIDTH * GameConfig::PLAYER_SHIELD_SCALE_FACTOR
		});


	Survivable& surv = registry.survivables.emplace(entity);
	surv.max_health = GameConfig::PLAYER_SHIELD_CAPACITY;
	surv.health = GameConfig::PLAYER_SHIELD_CAPACITY;

	Shield& shield = registry.shields.emplace(entity);
	shield.owner = parent;

	Armor& armor = registry.armors.emplace(entity);
	armor.thickness = PLAYER_ARMOR_THICKNESS;


	Enemy& enemy = registry.enemies.emplace(entity);
	enemy.type = EnemyType::CRUISER;
	enemy.impact_damage = CRUISER_IMPACT_DAMAGE; 
	enemy.has_weapon = true; 

	Attach at;
	at.parent = parent;
	at.local_offset = { 0.f, 0.f };
	at.local_angle = 0.f;
	at.inherit_position = true;
	at.inherit_angle = true;
	at.inherit_scale = Attach::ScaleInherit::FlipXOnly;
	at.base_scale = motion.scale;
	registry.attaches.emplace(entity, at);

	HealthBar& hb = registry.healthBars.emplace(entity);
	hb.size = vec2({ 80.f, 8.f });
	hb.offset = vec2({ 0.f, -PLAYER_1_HEIGHT * 1.1f });
	hb.full_color = { 5.0f, 5.0f, 5.0f };
	hb.empty_color = { 5.0f, 5.0f, 5.0f };


	MeshBoundingBox bbox = generateMeshBoundingBox(mesh.vertices, mesh.vertex_indices);
	bbox.mass = PLAYER_MASS;
	registry.meshBoundingBoxes.emplace(entity, bbox);
	registry.aabb.emplace(entity);

	DamageSkins& skins = registry.damageSkins.emplace(entity);
	skins.teture_normal = TEXTURE_ASSET_ID::SHIELD;
	skins.texture_1 = TEXTURE_ASSET_ID::SHIELD;
	skins.texture_2 = TEXTURE_ASSET_ID::SHIELD_DAMAGED_1;
	skins.mid_threshold = 0.8f;
	skins.low_threshold = 0.5f;
	skins.stage = -1;

	registry.renderRequests.insert(entity, {
		TEXTURE_ASSET_ID::SHIELD,
		EFFECT_ASSET_ID::TEXTURED,
		GEOMETRY_BUFFER_ID::SHIELD
		});

	// Set render layer for shield
	registry.renderLayers.emplace(entity).layer = GameConfig::LAYER_SHIELD;

	return entity;
}
