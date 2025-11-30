#include "shooting_system.hpp"
#include "world_init.hpp"
#include "render_system.hpp"
#include "audio_system.hpp"
#include "tiny_ecs_registry.hpp"
#include "components.hpp"
#include "game_config.hpp"
#include "tutorial_system.hpp"
#include <cmath>
#include <vector>

using namespace GameConfig;

extern ECSRegistry registry;

namespace WeaponPrototypes {
    Weapon create_weapon(ShellType type) {
        Weapon weapon;
        
        Shell& shell_proto = weapon.shell_proto;
        shell_proto.type = type;
        
        switch (type) {
            case ShellType::AP:
                shell_proto.penetration = AP_PENETRATION;
                shell_proto.base_penetration = AP_PENETRATION;
                shell_proto.dmg_base = AP_DAMAGE_BASE;
                shell_proto.dmg_bonus_range = AP_DAMAGE_BONUS_RANGE;
                shell_proto.shell_speed = AP_SHELL_SPEED;
                shell_proto.can_ricochet = true;
                shell_proto.ricochet_angle_deg = RICOCHET_ANGLE_THRESHOLD_DEG;
                shell_proto.ricochet_pen_factor = RICOCHET_PENETRATION_FACTOR;
                weapon.firing_cooldown_ms = AP_FIRING_COOLDOWN_MS;
                break;
                
            case ShellType::HE:
                shell_proto.penetration = HE_PENETRATION;
                shell_proto.base_penetration = HE_PENETRATION;
                shell_proto.dmg_base = HE_DAMAGE_BASE;
                shell_proto.dmg_bonus_range = HE_DAMAGE_BONUS_RANGE;
                shell_proto.shell_speed = HE_SHELL_SPEED;
                shell_proto.can_ricochet = false;
                // No ricochet parameters needed for HE shells
                weapon.firing_cooldown_ms = HE_FIRING_COOLDOWN_MS;
                break;
                
            case ShellType::Bullet:
                shell_proto.penetration = BULLET_PENETRATION;
                shell_proto.base_penetration = BULLET_PENETRATION;
                shell_proto.dmg_base = BULLET_DAMAGE_BASE;
                shell_proto.dmg_bonus_range = BULLET_DAMAGE_BONUS_RANGE;
                shell_proto.shell_speed = BULLET_SHELL_SPEED;
                shell_proto.can_ricochet = true;
                shell_proto.ricochet_angle_deg = RICOCHET_ANGLE_THRESHOLD_DEG;
                shell_proto.ricochet_pen_factor = RICOCHET_PENETRATION_FACTOR;
                weapon.firing_cooldown_ms = BULLET_FIRING_COOLDOWN_MS;
                break;
        }
        
        return weapon;
    }
}

ShootingSystem::ShootingSystem(std::default_random_engine* rng)
    : player_shoot_timer_ms(0.f)
    , cruiser_shoot_timer_ms(0.f)
    , rng(rng)
    , uniform_dist(0.f, 1.f) {
}

vec2 ShootingSystem::calculate_gun_world_position(const Motion& motion, const vec2& local_offset) {
    float cos_angle = cosf(motion.angle);
    float sin_angle = sinf(motion.angle);
    return {
        motion.position.x + local_offset.x * cos_angle - local_offset.y * sin_angle,
        motion.position.y + local_offset.x * sin_angle + local_offset.y * cos_angle
    };
}

void ShootingSystem::update_player_shooting(float elapsed_ms, Entity player, vec2 mouse_pos,
                                             bool mouse_button_held, RenderSystem* renderer, AudioSystem* audio_system,
                                             float spread_override) {
    // Update shoot cooldown
    if (player_shoot_timer_ms > 0.f) {
        player_shoot_timer_ms -= elapsed_ms;
    }

    // Check if should shoot
    if (!mouse_button_held)
        return;
    if (player_shoot_timer_ms > 0.f)
        return;

    // Check if player exists and alive
    if (!registry.motions.has(player))
        return;
    if (registry.deathTimers.has(player))
        return;
    if (!registry.gunPoints.has(player))
        return;

    Motion& player_motion = registry.motions.get(player);
    GunPoint& gunPoint = registry.gunPoints.get(player);

    std::vector<vec2> gun_offsets;
	gun_offsets.push_back(gunPoint.position);
	for (const GunPointSlot& extra : gunPoint.additional_offsets) {
		gun_offsets.push_back(extra.offset);
	}

    bool fired = false;
    Weapon weapon;
    if (registry.weapons.has(player)) {
        weapon = registry.weapons.get(player);
    } else {
        weapon = WeaponPrototypes::create_weapon(PLAYER_DEFAULT_SHELL_TYPE);
        registry.weapons.emplace(player, weapon);
    }

    // Use spread override if provided, otherwise use default
    float spread_deg = (spread_override >= 0.f) ? spread_override : PLAYER_SHOOT_SPREAD_DEG;

    for (const vec2& local_offset : gun_offsets) {
        vec2 gun_world_pos = calculate_gun_world_position(player_motion, local_offset);
        vec2 direction = mouse_pos - gun_world_pos;
        float distance_squared = direction.x * direction.x + direction.y * direction.y;
        if (distance_squared <= 0.000001f)
            continue;

        direction = glm::normalize(direction);
        shoot_shell(player, gun_world_pos, direction, weapon, spread_deg, renderer);
        fired = true;
    }
    
	if (fired) {
		player_shoot_timer_ms = weapon.firing_cooldown_ms;
		if (audio_system != nullptr) {
			audio_system->play_sound("shoot",0.2f);
		}
		if (renderer != nullptr) {
			renderer->notifyReticleShot();
		}
			if (registry.sniperAimingModes.has(player)) {
				SniperAimingMode& sniper = registry.sniperAimingModes.get(player);
				if (sniper.active) {
					sniper.fired_color_timer_ms = GameConfig::SniperMode::AIMING_LINE_FIRED_DURATION_MS;
					for (Entity emitter_entity : sniper.muzzle_flash_emitters) {
						if (!registry.particleEmitters.has(emitter_entity))
							continue;
						ParticleEmitter& muzzle = registry.particleEmitters.get(emitter_entity);
						muzzle.emission_accumulator += GameConfig::SniperMode::MUZZLE_FLASH_PARTICLE_BURST;
					}
				}
			}
			if (tutorial_system != nullptr) {
				tutorial_system->onPlayerShot(weapon.shell_proto.type);
			}
	}
}

void ShootingSystem::update_enemy_shooting(float elapsed_ms, Entity player, RenderSystem* renderer) {
    cruiser_shoot_timer_ms -= elapsed_ms;
    bool cruisers_can_shoot = (cruiser_shoot_timer_ms <= 0.f);

    // Fire one shell from each cruiser towards the player
    for (uint i = 0; i < registry.deadlys.entities.size(); i++) {
        Entity entity = registry.deadlys.entities[i];

        // Skip shells
        if (registry.shells.has(entity)) {
            continue;
        }
        if (!registry.motions.has(entity)) {
            continue;
        }

        // Check if this entity has a gun point component
        if (!registry.gunPoints.has(entity)) {
            continue;
        }

        // Check if enemy's AABB is touching any screen bounds - disable shooting if so
        if (registry.aabb.has(entity)) {
            const AxisAlignedBoundingBox& enemy_aabb = registry.aabb.get(entity);
            
            bool touching_left = enemy_aabb.min.x <= 0.f;
            bool touching_right = enemy_aabb.max.x >= window_width_px;
            bool touching_top = enemy_aabb.min.y <= 0.f;
            bool touching_bottom = enemy_aabb.max.y >= window_height_px;
            
            if (touching_left || touching_right || touching_top || touching_bottom) {
                continue;
            }
        }

        // Determine if this is a boss turret
        bool is_boss_turret = false;
        if (registry.enemies.has(entity) && registry.enemies.get(entity).type == EnemyType::BOSS_MODULE) {
            if (registry.bossmodules.has(entity) && registry.bossmodules.get(entity).type == BossModuleType::Turret) {
                is_boss_turret = true;
            }
        }

        bool should_shoot = false;

        if (is_boss_turret) {
            if (registry.weapons.has(entity)) {
                Weapon& weapon = registry.weapons.get(entity);
                weapon.firing_cooldown_ms -= elapsed_ms;
                if (weapon.firing_cooldown_ms <= 0.f) {
                    should_shoot = true;
                }
            }
        } else {
            if (cruisers_can_shoot) {
                should_shoot = true;
            }
        }

        if (!should_shoot) continue;

        Motion& enemy_motion = registry.motions.get(entity);
        GunPoint& gunPoint = registry.gunPoints.get(entity);

        // Calculate gun point world position
        vec2 gun_world_pos = calculate_gun_world_position(enemy_motion, gunPoint.position);

        // Direction from enemy gun point to player
        if (!registry.motions.has(player)) {
            continue;
        }
        Motion& player_motion = registry.motions.get(player);
        vec2 direction = player_motion.position - gun_world_pos;
        float distance_squared = direction.x * direction.x + direction.y * direction.y;

        // Normalize direction
        if (distance_squared > 0.000001f) {
            direction = glm::normalize(direction);

            // Get/Create weapon component for enemy
            Weapon weapon;
            if (registry.weapons.has(entity)) {
                weapon = registry.weapons.get(entity);
            } else {
                weapon = WeaponPrototypes::create_weapon(ENEMY_DEFAULT_SHELL_TYPE);
                registry.weapons.emplace(entity, weapon);
            }

            Entity shell = shoot_shell(entity, gun_world_pos, direction, weapon, ENEMY_SHOOT_SPREAD_DEG, renderer);

           //  Mark enemy shells as deadly to the player
            registry.deadlys.emplace(shell);

            // Reset cooldown
            if (is_boss_turret) {
                // Boss turret cooldown: rand [250, 1000] ms
                float random_cooldown = 250.f + (uniform_dist(*rng) * 750.f);
                registry.weapons.get(entity).firing_cooldown_ms = random_cooldown;
            }
        }
    }

    if (cruisers_can_shoot) {
        cruiser_shoot_timer_ms = CRUISER_FIRING_COOLDOWN_MS;
    }
}

Entity ShootingSystem::shoot_shell(Entity shooter, vec2 gun_world_pos, vec2 direction,
                                   const Weapon& weapon, float spread_deg, RenderSystem* renderer) {
    // Add random spread to shooting angle
    float spread_radians = (uniform_dist(*rng) * 2.0f - 1.0f) * spread_deg * (M_PI / 180.0f);
    
    // Apply rotation to direction vector
    float cos_spread = cosf(spread_radians);
    float sin_spread = sinf(spread_radians);
    vec2 spread_direction = {
        direction.x * cos_spread - direction.y * sin_spread,
        direction.x * sin_spread + direction.y * cos_spread
    };
    
    vec2 shell_velocity = {spread_direction.x, spread_direction.y};
    shell_velocity *= weapon.shell_proto.shell_speed;

    Entity shell = createShell(renderer, gun_world_pos, shell_velocity, shooter, weapon);

    bool fired_from_sniper = false;
    if (registry.players.has(shooter) && registry.sniperAimingModes.has(shooter)) {
        SniperAimingMode& sniper = registry.sniperAimingModes.get(shooter);
        if (sniper.active) {
            fired_from_sniper = true;
            Entity trail = createParticleEmitter(renderer, shell, ParticleEmitterPreset::SniperTrail, vec2(0.f));
            if (registry.particleEmitters.has(trail)) {
                ParticleEmitter& emitter = registry.particleEmitters.get(trail);
                emitter.enabled = true;
            }
        }
    }

    if (registry.shells.has(shell)) {
        registry.shells.get(shell).is_sniper_shot = fired_from_sniper;
    }

    if (registry.enemies.has(shooter) && !registry.players.has(shooter)) {
        Entity trail = createParticleEmitter(renderer, shell, ParticleEmitterPreset::EnemyShellTrail, vec2(0.f));
        if (registry.particleEmitters.has(trail)) {
            ParticleEmitter& emitter = registry.particleEmitters.get(trail);
            emitter.enabled = true;
        }
    }

    return shell;
}
