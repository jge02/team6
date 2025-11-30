#include "spawning_system.hpp"
#include "world_init.hpp"
#include "render_system.hpp"
#include "tiny_ecs_registry.hpp"
#include "game_config.hpp"
#include "components.hpp" 
#include "audio_system.hpp"
#include "world_system.hpp"
#include <cmath>
#include <algorithm>
#include <vector>

using namespace GameConfig;

extern ECSRegistry registry;

SpawningSystem::SpawningSystem(std::default_random_engine* rng)
    : next_cruiser_spawn(0.f)
    , next_fish_spawn(0.f)
    , next_shield_spawn(0.f)
    , next_freeze_spawn(0.f)
    , next_gunpoint_spawn(0.f)
    , next_helgedog_spawn(0.f)
    , rng(rng)
    , uniform_dist(0.f, 1.f)
    , is_boss_fight(false)
    , boss_spawned_this_cycle(false)
    , next_boss_threshold(BOSS_TRIGGER_SCORE)
    , current_boss()             
    , boss_round(0)
    , powerup_global_cooldown(0.f)
    , next_blackhole_spawn_ms(0.f)
{
    auto init_delay = [&](float base_delay_ms) {
        float factor = SPAWN_DELAY_RANDOM_MIN + uniform_dist(*rng) * (SPAWN_DELAY_RANDOM_MAX - SPAWN_DELAY_RANDOM_MIN);
        float stagger = POWERUP_STAGGER_EXTRA_MS * uniform_dist(*rng);
        return base_delay_ms * factor + stagger;
    };

    next_fish_spawn = init_delay(FISH_SPAWN_DELAY_MS);
    next_shield_spawn = init_delay(SHIELD_SPAWN_DELAY_MS);
    next_freeze_spawn = init_delay(FREEZE_SPAWN_DELAY_MS);
    next_gunpoint_spawn = init_delay(GUNPOINT_SPAWN_DELAY_MS);
}

// get player's score
int SpawningSystem::get_player_score() const {
    if (!registry.players.entities.empty()) {
        Entity player = registry.players.entities[0];
        if (registry.players.has(player)) {
            return registry.players.get(player).score;
        }
    }
    return 0;
}

// return whether BOSS is alive or not
bool SpawningSystem::is_boss_alive() const {
    if (!registry.survivables.has(current_boss))
        return false;
    return registry.survivables.get(current_boss).health > 0;
}


void SpawningSystem::update_spawning(float elapsed_ms, RenderSystem* renderer, float current_speed,
                                      float window_width, float window_height) {
	if (powerup_global_cooldown > 0.f) {
		powerup_global_cooldown -= elapsed_ms;
		if (powerup_global_cooldown < 0.f)
			powerup_global_cooldown = 0.f;
	}

    if (is_boss_fight) {
        if (is_boss_alive()) {
            spawn_from_boss_generators(elapsed_ms, renderer, current_speed);
            spawn_fish(elapsed_ms, renderer, current_speed/2.0f, window_width, window_height);
            spawn_powerup_shield(elapsed_ms, renderer, current_speed/2.0f, window_width, window_height);
            spawn_powerup_freeze(elapsed_ms, renderer, current_speed/2.0f, window_width, window_height);
            spawn_powerup_gunpoint(elapsed_ms, renderer, current_speed/2.0f, window_width, window_height);
            spawn_black_holes_for_boss3(elapsed_ms, renderer, current_speed, window_width, window_height);

            return;
        }
        // Boss defeated! Switch back to normal battle music
        if (audio_system != nullptr) {
            audio_system->switch_music("battle", 1000);  // 1 second fade back to battle music
            printf("Boss defeated! Switching back to battle music.\n");
        }

        is_boss_fight = false;   
        boss_spawned_this_cycle = false;
        next_boss_threshold += 100;
        current_boss = Entity();

        boss_round = (boss_round + 1) % 3;  // boss number change to 3 when added balck hole boss
      
    }

    // Check wheher should move to BOSS fight
     int score = get_player_score();
     if (!boss_spawned_this_cycle && score >= next_boss_threshold) {
         spawn_boss(renderer, window_width);
         return; 
     }
   
    spawn_cruisers(elapsed_ms, renderer, current_speed, window_width, window_height);
    spawn_fish(elapsed_ms, renderer, current_speed, window_width, window_height);
	spawn_helldog(elapsed_ms, renderer, current_speed, window_width, window_height);
    spawn_powerup_shield(elapsed_ms, renderer, current_speed, window_width, window_height);
    spawn_powerup_freeze(elapsed_ms, renderer, current_speed, window_width, window_height);
    spawn_powerup_gunpoint(elapsed_ms, renderer, current_speed, window_width, window_height);
}

void SpawningSystem::spawn_cruisers(float elapsed_ms, RenderSystem* renderer, float current_speed,
                                     float window_width, float /*window_height*/) {
    next_cruiser_spawn -= elapsed_ms * current_speed;
    
    if (registry.deadlys.components.size() <= MAX_NUM_DEADLYS && next_cruiser_spawn < 0.f) {
        // Reset timer with some randomness
        next_cruiser_spawn = (CRUISER_SPAWN_DELAY_MS * SPAWN_DELAY_RANDOM_MIN) + uniform_dist(*rng) * (CRUISER_SPAWN_DELAY_MS * (SPAWN_DELAY_RANDOM_MAX - SPAWN_DELAY_RANDOM_MIN));
        
        // Create cruiser with random initial position, moving top to bottom
        float spawn_x = 50.f + uniform_dist(*rng) * (window_width - 100.f);
        float spawn_y = -OFFSCREEN_SPAWN_OFFSET;

        const bool use_alt = (uniform_dist(*rng) < 0.5f);

        Entity cruiser = use_alt
            ? createCruiser(renderer, vec2(spawn_x, spawn_y))       // type1
            : createCruiser_1(renderer, vec2(spawn_x, spawn_y));    // type2
        
        if (registry.motions.has(cruiser)) {
            Motion& motion = registry.motions.get(cruiser);
            motion.velocity = { 0.f, CRUISER_MOVE_SPEED };
            motion.angle = -M_PI / 2.0f;
        }

        // Add gun point component to the cruiser
        GunPoint& gunPoint = registry.gunPoints.emplace(cruiser);
        gunPoint.position = use_alt ? CRUISER_GUNPOINT_OFFSET : CRUISER_1_GUNPOINT_OFFSET;
        gunPoint.angle = 0.f;
    }
}

void SpawningSystem::spawn_fish(float elapsed_ms, RenderSystem* renderer, float current_speed,
                                 float window_width, float /*window_height*/) {
    float effective_speed = 1.f + (current_speed - 1.f) * POWERUP_SPEED_SCALING;
    next_fish_spawn -= elapsed_ms * effective_speed;
    if (powerup_global_cooldown > 0.f)
        return;

	if (registry.eatables.components.size() <= MAX_NUM_FISH && next_fish_spawn < 0.f) {
		// Reset timer with some randomness
		next_fish_spawn = (FISH_SPAWN_DELAY_MS * SPAWN_DELAY_RANDOM_MIN) + uniform_dist(*rng) * (FISH_SPAWN_DELAY_MS * (SPAWN_DELAY_RANDOM_MAX - SPAWN_DELAY_RANDOM_MIN));
		next_fish_spawn += POWERUP_STAGGER_EXTRA_MS * uniform_dist(*rng);
        
        // Create fish spawning from top, moving downward
        float spawn_x = 50.f + uniform_dist(*rng) * (window_width - 100.f);
        float spawn_y = -OFFSCREEN_SPAWN_OFFSET;
        Entity fish = createPowerUp_Health(renderer, vec2(spawn_x, spawn_y));
        
        if (registry.motions.has(fish)) {
            Motion& motion = registry.motions.get(fish);
            motion.velocity = { 0.f, FISH_MOVE_SPEED };
            motion.angle = -M_PI / 2.0f;
        }

		powerup_global_cooldown = POWERUP_GLOBAL_COOLDOWN_MS;
    }
}

void SpawningSystem::spawn_powerup_shield(float elapsed_ms, RenderSystem* renderer, float current_speed,
    float window_width, float /*window_height*/) {
    
    float effective_speed = 1.f + (current_speed - 1.f) * POWERUP_SPEED_SCALING;
    next_shield_spawn -= elapsed_ms * effective_speed;
    if (powerup_global_cooldown > 0.f)
        return;

	if (registry.eatables.components.size() <= MAX_NUM_FISH && next_shield_spawn < 0.f) {
		// Reset timer with some randomness
		next_shield_spawn = (SHIELD_SPAWN_DELAY_MS * SPAWN_DELAY_RANDOM_MIN) + uniform_dist(*rng) * (SHIELD_SPAWN_DELAY_MS * (SPAWN_DELAY_RANDOM_MAX - SPAWN_DELAY_RANDOM_MIN));
		next_shield_spawn += POWERUP_STAGGER_EXTRA_MS * uniform_dist(*rng);

        // Create fish spawning from top, moving downward
        float spawn_x = 50.f + uniform_dist(*rng) * (window_width - 100.f);
        float spawn_y = -OFFSCREEN_SPAWN_OFFSET;
        Entity e = createPowerUp_Shield(renderer, vec2(spawn_x, spawn_y));

        if (registry.motions.has(e)) {
            Motion& motion = registry.motions.get(e);
            motion.velocity = { 0.f, SHIELD_MOVE_SPEED };
            motion.angle = -M_PI / 2.0f;
        }

		powerup_global_cooldown = POWERUP_GLOBAL_COOLDOWN_MS;
    }
}

void SpawningSystem::spawn_helldog(float elapsed_ms, RenderSystem* renderer, float current_speed,
    float window_width, float /*window_height*/)
{
    next_helgedog_spawn -= elapsed_ms * current_speed;

    if(registry.deadlys.components.size() <= MAX_NUM_DEADLYS && next_helgedog_spawn < 0.f){
        // Reset timer with some randomness
        next_helgedog_spawn = (HELLDOG_SPAWN_DELAY_MS * SPAWN_DELAY_RANDOM_MIN) + uniform_dist(*rng) * (HELLDOG_SPAWN_DELAY_MS * (SPAWN_DELAY_RANDOM_MAX - SPAWN_DELAY_RANDOM_MIN));

        // Create helgedog spawning from top, moving downward
        float spawn_x = 50.f + uniform_dist(*rng) * (window_width - 100.f);
        float spawn_y = -OFFSCREEN_SPAWN_OFFSET;

      
        Entity helldog = createHellDog(renderer, vec2(spawn_x, spawn_y));

        
        if (registry.motions.has(helldog)) {
            Motion& motion = registry.motions.get(helldog);
            motion.velocity = { 0.f, HELLDOG_MOVE_SPEED };
            motion.angle = -M_PI / 2.0f;
        }
    }
}

void SpawningSystem::spawn_boss(RenderSystem* renderer, float window_width) {
    if (boss_spawned_this_cycle) return;  // Only 1 BOSS in the same time
    // Spawn boss above the screen for entering animation
     // Switch to boss battle music
    if (audio_system != nullptr) {
        audio_system->switch_music("boss", 1500);  // 1.5 second fade
    }

    if (boss_round == 0) {
        current_boss = createBoss(renderer, vec2(window_width * 0.5f, BOSS_Y_POSITION - 400.f));
    }
    
    if (boss_round == 1){
        current_boss = createBoss2(renderer, vec2(window_width * 0.5f, BOSS_Y_POSITION - 400.f));
    }

    if (boss_round == 2) {
        current_boss = createBoss3(renderer, vec2(window_width * 0.5f, BOSS_Y_POSITION - 400.f)); 
        next_blackhole_spawn_ms = 0.f;
    }

    next_blackhole_spawn_ms = 0.f;
    boss_spawned_this_cycle = true;
    is_boss_fight = true; 
    printf("BOSS FIGHT!\n");
}

void SpawningSystem::spawn_powerup_freeze(float elapsed_ms, RenderSystem* renderer, float current_speed,
    float window_width, float /*window_height*/) {
    
    float effective_speed = 1.f + (current_speed - 1.f) * POWERUP_SPEED_SCALING;
    next_freeze_spawn -= elapsed_ms * effective_speed;
    if (powerup_global_cooldown > 0.f)
        return;

	if (registry.eatables.components.size() <= MAX_NUM_FISH && next_freeze_spawn < 0.f) {
		// Reset timer 
		next_freeze_spawn = (FREEZE_SPAWN_DELAY_MS * SPAWN_DELAY_RANDOM_MIN) + uniform_dist(*rng) * (FREEZE_SPAWN_DELAY_MS * (SPAWN_DELAY_RANDOM_MAX - SPAWN_DELAY_RANDOM_MIN));
		next_freeze_spawn += POWERUP_STAGGER_EXTRA_MS * uniform_dist(*rng);

        // Create freeze powerup
        float spawn_x = 50.f + uniform_dist(*rng) * (window_width - 100.f);
        float spawn_y = -OFFSCREEN_SPAWN_OFFSET;
        Entity e = createPowerUp_Freeze(renderer, vec2(spawn_x, spawn_y));

        if (registry.motions.has(e)) {
            Motion& motion = registry.motions.get(e);
            motion.velocity = { 0.f, FREEZE_MOVE_SPEED };
            motion.angle = -M_PI / 2.0f;
        }

		powerup_global_cooldown = POWERUP_GLOBAL_COOLDOWN_MS;
    }
}

void SpawningSystem::spawn_powerup_gunpoint(float elapsed_ms, RenderSystem* renderer, float current_speed,
    float window_width, float /*window_height*/)
{

	float effective_speed = 1.f + (current_speed - 1.f) * POWERUP_SPEED_SCALING;
	next_gunpoint_spawn -= elapsed_ms * effective_speed;
    if (powerup_global_cooldown > 0.f)
        return;

	if (registry.eatables.components.size() <= MAX_NUM_FISH && next_gunpoint_spawn < 0.f) {
		// Reset timer
		next_gunpoint_spawn = (GUNPOINT_SPAWN_DELAY_MS * SPAWN_DELAY_RANDOM_MIN) + uniform_dist(*rng) * (GUNPOINT_SPAWN_DELAY_MS * (SPAWN_DELAY_RANDOM_MAX - SPAWN_DELAY_RANDOM_MIN));
		next_gunpoint_spawn += POWERUP_STAGGER_EXTRA_MS * uniform_dist(*rng);

		float spawn_x = 50.f + uniform_dist(*rng) * (window_width - 100.f);
		float spawn_y = -OFFSCREEN_SPAWN_OFFSET;
		Entity e = createPowerUp_GunPoint(renderer, vec2(spawn_x, spawn_y));

		if (registry.motions.has(e)) {
			Motion& motion = registry.motions.get(e);
			motion.velocity = { 0.f, GUNPOINT_MOVE_SPEED };
			motion.angle = -M_PI / 2.0f;
		}

		powerup_global_cooldown = POWERUP_GLOBAL_COOLDOWN_MS;
	}
}

void SpawningSystem::spawn_from_boss_generators(float elapsed_ms, RenderSystem* renderer, float current_speed)
{
    if (!registry.survivables.has(current_boss) ||
        registry.survivables.get(current_boss).health <= 0)
        return;

    for (uint i = 0; i < registry.bossmodules.components.size(); ++i) {
        Entity module_entity = registry.bossmodules.entities[i];
        BossModule& bm = registry.bossmodules.components[i];

        if (bm.type != BossModuleType::Spawner)
            continue;
        if (bm.boss != current_boss)
            continue;

        if (!registry.survivables.has(module_entity) ||
            registry.survivables.get(module_entity).health <= 0)
            continue;

        if (!registry.motions.has(module_entity))
            continue;

        if (bm.spawn_cooldown_ms <= 0.f)
            continue; 

        bm.spawn_timer_ms -= elapsed_ms * current_speed;
        if (bm.spawn_timer_ms > 0.f)
            continue;

        bm.spawn_timer_ms += bm.spawn_cooldown_ms;

        Motion& module_motion = registry.motions.get(module_entity);

        int burst = std::max(1, bm.spawn_burst_count);
        for (int k = 0; k < burst; ++k) {
      
            float offset_x = (-20.f + 40.f * uniform_dist(*rng));
            vec2 spawn_pos = module_motion.position + vec2(offset_x, 100.f);

            Entity enemy;
            if (bm.spawn_enemy_type == EnemyType::HELLDOG) {
                enemy = createHellDog(renderer, spawn_pos);
                Enemy& e = registry.enemies.get(enemy);
                e.award_score_on_death = false;     
            }
            else {
                enemy = createHellDog(renderer, spawn_pos);
            }

            if (registry.motions.has(enemy)) {
                Motion& em = registry.motions.get(enemy);
                em.velocity = { 0.f, HELLDOG_MOVE_SPEED };
                em.angle = -M_PI / 2.0f;
            }
        }
    }
}

void SpawningSystem::spawn_black_holes_for_boss3(float elapsed_ms, RenderSystem* renderer,
    float current_speed, float window_width, float window_height)
{

    if (!registry.survivables.has(current_boss) ||
        registry.survivables.get(current_boss).health <= 0)
        return;
    if (!registry.motions.has(current_boss))
        return;

    if (!registry.bosses.has(current_boss))
        return;
    const Boss& boss_tag = registry.bosses.get(current_boss);
    if (!boss_tag.can_spawn_black_holes)
        return;


    next_blackhole_spawn_ms -= elapsed_ms * current_speed;
    if (next_blackhole_spawn_ms > 0.f)
        return;


    size_t active_blackholes = registry.blackHoles.components.size();
    if (active_blackholes >= (size_t)GameConfig::BOSS_3_MAX_ACTIVE_BLACK_HOLES) {
        next_blackhole_spawn_ms = 500.f; 
        return;
    }

    float cooldown_base = GameConfig::BOSS_3_BLACK_HOLE_COOLDOWN_MS;
    float jitter = GameConfig::BOSS_3_BLACK_HOLE_COOLDOWN_JITTER;
    float min_factor = std::max(0.f, 1.f - jitter);
    float max_factor = 1.f + jitter;
    float cooldown_factor = min_factor + uniform_dist(*rng) * (max_factor - min_factor);
    next_blackhole_spawn_ms = cooldown_base * cooldown_factor;

    float margin_x = 80.f;
    float min_x = margin_x;
    float max_x = std::max(min_x + 1.f, window_width - margin_x);

    float min_y = window_height * 0.35f;
    float max_y = std::max(min_y + 1.f, window_height - 120.f);

    std::vector<vec2> occupied_positions;
    occupied_positions.reserve(registry.blackHoles.components.size());
    for (size_t i = 0; i < registry.blackHoles.components.size(); ++i) {
        Entity hole_entity = registry.blackHoles.entities[i];
        if (registry.motions.has(hole_entity)) {
            occupied_positions.push_back(registry.motions.get(hole_entity).position);
        }
    }

    int max_spawnable = std::min(GameConfig::BOSS_3_BLACK_HOLES_PER_SPAWN,
        (int)GameConfig::BOSS_3_MAX_ACTIVE_BLACK_HOLES - (int)active_blackholes);
    if (max_spawnable <= 0)
        return;
    std::uniform_int_distribution<int> holes_dist(1, max_spawnable);
    int holes_to_spawn = holes_dist(*rng);

    const float min_dist_sq = GameConfig::BOSS_3_BLACK_HOLE_MIN_DISTANCE * GameConfig::BOSS_3_BLACK_HOLE_MIN_DISTANCE;

    for (int h = 0; h < holes_to_spawn; ++h) {
        vec2 spawn_pos = { 0.f, 0.f };
        bool found = false;
        const int max_attempts = 10;
        for (int attempt = 0; attempt < max_attempts; ++attempt) {
            float spawn_x = min_x + uniform_dist(*rng) * (max_x - min_x);
            float spawn_y = min_y + uniform_dist(*rng) * (max_y - min_y);
            vec2 candidate = { spawn_x, spawn_y };

            bool overlaps = false;
            for (const vec2& existing : occupied_positions) {
                float dx = candidate.x - existing.x;
                float dy = candidate.y - existing.y;
                float dist_sq = dx * dx + dy * dy;
                if (dist_sq < min_dist_sq) {
                    overlaps = true;
                    break;
                }
            }

            if (!overlaps) {
                spawn_pos = candidate;
                found = true;
                break;
            }
        }
        if (!found)
            continue;
        
        float scale_min = GameConfig::BOSS_3_BLACK_HOLE_SCALE_MIN;
		float scale_factor = scale_min;
		float scale_range = GameConfig::BOSS_3_BLACK_HOLE_SCALE_MAX - scale_min;
		if (scale_range > 0.f)
			scale_factor = scale_min + uniform_dist(*rng) * scale_range;

        Entity hole = createBlackHole(renderer, spawn_pos, GameConfig::BOSS_3_BLACK_HOLE_STRENGTH);
		BlackHole* hole_comp_ptr = registry.blackHoles.has(hole) ? &registry.blackHoles.get(hole) : nullptr;
		Motion* hole_motion_ptr = registry.motions.has(hole) ? &registry.motions.get(hole) : nullptr;
		float base_radius = GameConfig::BOSS_3_BLACK_HOLE_RADIUS_OVERRIDE * scale_factor;
		float visual_radius = base_radius * GameConfig::BOSS_3_BLACK_HOLE_VISUAL_RADIUS_RATIO;
		if (hole_comp_ptr) {
			BlackHole& hole_comp = *hole_comp_ptr;
			hole_comp.strength = GameConfig::BOSS_3_BLACK_HOLE_STRENGTH;
			hole_comp.radius = base_radius;
			hole_comp.damage_radius_factor = GameConfig::BOSS_3_BLACK_HOLE_DAMAGE_RADIUS_RATIO;
			hole_comp.damage_radius = hole_comp.radius * hole_comp.damage_radius_factor;
			hole_comp.visual_radius_factor = GameConfig::BOSS_3_BLACK_HOLE_VISUAL_RADIUS_RATIO;
			hole_comp.duration_ms = GameConfig::BOSS_3_BLACK_HOLE_DURATION_MS;
			hole_comp.elapsed_ms = 0.f;
			hole_comp.base_particle_rate = GameConfig::BLACK_HOLE_PARTICLE_RATE * GameConfig::BOSS_3_BLACK_HOLE_PARTICLE_SCALE;
			hole_comp.base_particle_start_alpha = GameConfig::BLACK_HOLE_PARTICLE_START_ALPHA;
			hole_comp.base_particle_end_alpha = GameConfig::BLACK_HOLE_PARTICLE_END_ALPHA;

            if (hole_comp.particle_emitter != Entity() && registry.particleEmitters.has(hole_comp.particle_emitter)) {
                ParticleEmitter& emitter = registry.particleEmitters.get(hole_comp.particle_emitter);
                emitter.emission_rate = hole_comp.base_particle_rate;
            }
        }
		if (hole_motion_ptr) {
			Motion& hm = *hole_motion_ptr;
			hm.scale = vec2({ visual_radius, visual_radius });
			if (hole_comp_ptr) {
				hole_comp_ptr->base_scale = hm.scale;
			}
			occupied_positions.push_back(hm.position);
		}

        active_blackholes++;
        if (active_blackholes >= (size_t)GameConfig::BOSS_3_MAX_ACTIVE_BLACK_HOLES)
            break;
    }
}

