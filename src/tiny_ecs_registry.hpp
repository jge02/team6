#pragma once
#include <vector>

#include "tiny_ecs.hpp"
#include "components.hpp"

class ECSRegistry
{
	// Callbacks to remove a particular or all entities in the system
	std::vector<ContainerInterface*> registry_list;

public:
	// Manually created list of all components this game has
	ComponentContainer<LightUp> lightUps;
	ComponentContainer<DeathTimer> deathTimers;
	ComponentContainer<Motion> motions;
	ComponentContainer<CurveMotion> curveMotions;
	ComponentContainer<Collision> collisions;
	ComponentContainer<Player> players;
	ComponentContainer<Enemy> enemies;
	ComponentContainer<Mesh*> meshPtrs;
	ComponentContainer<MeshBoundingBox> meshBoundingBoxes;
	ComponentContainer<AxisAlignedBoundingBox> aabb;
	ComponentContainer<RenderRequest> renderRequests;
	ComponentContainer<ScreenState> screenStates;
	ComponentContainer<Eatable> eatables;
	ComponentContainer<Deadly> deadlys;
	ComponentContainer<DebugComponent> debugComponents;
	ComponentContainer<vec3> colors;
	ComponentContainer<Shell> shells;
	ComponentContainer<GunPoint> gunPoints;
	ComponentContainer<Weapon> weapons;
	ComponentContainer<Survivable> survivables;
	ComponentContainer<ScrollSpeed> scrollSpeeds;
	ComponentContainer<FlickerOpacity> flickerOpacities;
	ComponentContainer<Armor> armors;
	ComponentContainer<Text> texts;
	ComponentContainer<UIButton> uiButtons;
	ComponentContainer<MenuState> menuStates;
	ComponentContainer<SpriteSheet> spriteSheets;
	ComponentContainer<SubtextureUV> subtextureUVs;
	ComponentContainer<RenderLayer> renderLayers;
	ComponentContainer<Attach> attaches;
	ComponentContainer<EnemyHPLabel> enemyHPLabels;
	ComponentContainer<TutorialState> tutorialStates;
	ComponentContainer<TutorialTarget> tutorialTargets;
    ComponentContainer<TutorialEntity> tutorialEntities;
	ComponentContainer<DamageSkins> damageSkins;
	ComponentContainer<AIComponent> aiComponents;
	ComponentContainer<PowerUp> powerUps;
	ComponentContainer<Invincible> invincibles;
	ComponentContainer<DamageEvent> damageEvents;
	ComponentContainer<DamagePopup> damagePopups;
	ComponentContainer<Boss> bosses;
	ComponentContainer<BossModule> bossmodules;
	ComponentContainer<HitFlash> hitFlashes;
	ComponentContainer<DestroyOnAnimEnd> destroyOnAnimEnd;
	ComponentContainer<SpawnedExplosion> spawnedExplosion;
	ComponentContainer<HealthBar> healthBars;
	ComponentContainer<Shield> shields;
	ComponentContainer<Drifting> driftings;
	ComponentContainer<ParticleEmitter> particleEmitters;
	ComponentContainer<BlackHole> blackHoles;
	ComponentContainer<SniperAimingMode> sniperAimingModes;
	ComponentContainer<BossMainGun> bossMainGuns;


	// constructor that adds all containers for looping over them
	// IMPORTANT: Don't forget to add any newly added containers!
	ECSRegistry()
	{
		registry_list.push_back(&lightUps);
		registry_list.push_back(&deathTimers);
		registry_list.push_back(&motions);
		registry_list.push_back(&curveMotions);
		registry_list.push_back(&collisions);
		registry_list.push_back(&players);
		registry_list.push_back(&enemies);
		registry_list.push_back(&meshPtrs);
		registry_list.push_back(&meshBoundingBoxes);
		registry_list.push_back(&aabb);
		registry_list.push_back(&renderRequests);
		registry_list.push_back(&screenStates);
		registry_list.push_back(&eatables);
		registry_list.push_back(&deadlys);
		registry_list.push_back(&debugComponents);
		registry_list.push_back(&colors);
		registry_list.push_back(&shells);
		registry_list.push_back(&gunPoints);
		registry_list.push_back(&weapons);
		registry_list.push_back(&survivables);
		registry_list.push_back(&scrollSpeeds);
		registry_list.push_back(&flickerOpacities);
		registry_list.push_back(&armors);
		registry_list.push_back(&texts);
		registry_list.push_back(&uiButtons);
		registry_list.push_back(&menuStates);
		registry_list.push_back(&aiComponents);
		registry_list.push_back(&spriteSheets);
		registry_list.push_back(&subtextureUVs);
		registry_list.push_back(&renderLayers);
		registry_list.push_back(&attaches);
		registry_list.push_back(&enemyHPLabels);
		registry_list.push_back(&tutorialStates);
		registry_list.push_back(&tutorialTargets);
		registry_list.push_back(&tutorialEntities);
		registry_list.push_back(&powerUps);
		registry_list.push_back(&invincibles);
		registry_list.push_back(&damageEvents);
		registry_list.push_back(&damagePopups);
		registry_list.push_back(&bosses);
		registry_list.push_back(&bossmodules);
		registry_list.push_back(&damageSkins);
		registry_list.push_back(&hitFlashes);
		registry_list.push_back(&destroyOnAnimEnd);
		registry_list.push_back(&spawnedExplosion);
		registry_list.push_back(&healthBars);
		registry_list.push_back(&shields);
		registry_list.push_back(&driftings);
		registry_list.push_back(&particleEmitters);
		registry_list.push_back(&blackHoles);
		registry_list.push_back(&sniperAimingModes);
		registry_list.push_back(&bossMainGuns);
	}

	void clear_all_components() {
		for (ContainerInterface* reg : registry_list)
			reg->clear();
	}

	void list_all_components() {
		printf("Debug info on all registry entries:\n");
		for (ContainerInterface* reg : registry_list)
			if (reg->size() > 0)
				printf("%4d components of type %s\n", (int)reg->size(), typeid(*reg).name());
	}

	void list_all_components_of(Entity e) {
		printf("Debug info on components of entity %u:\n", (unsigned int)e);
		for (ContainerInterface* reg : registry_list)
			if (reg->has(e))
				printf("type %s\n", typeid(*reg).name());
	}

	void remove_all_components_of(Entity e) {
		for (ContainerInterface* reg : registry_list)
			reg->remove(e);
	}
};

extern ECSRegistry registry;