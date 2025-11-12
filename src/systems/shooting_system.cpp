#include "shooting_system.hpp"
#include "world_init.hpp"
#include "render_system.hpp"
#include "audio_system.hpp"
#include "tiny_ecs_registry.hpp"
#include "components.hpp"
#include "game_config.hpp"
#include "tutorial_system.hpp"
#include <cmath>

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

vec2 ShootingSystem::calculate_gun_world_position(const Motion& motion, const GunPoint& gunPoint) {
    float cos_angle = cosf(motion.angle);
    float sin_angle = sinf(motion.angle);
    return {
        motion.position.x + gunPoint.position.x * cos_angle - gunPoint.position.y * sin_angle,
        motion.position.y + gunPoint.position.x * sin_angle + gunPoint.position.y * cos_angle
    };
}

void ShootingSystem::update_player_shooting(float elapsed_ms, Entity player, vec2 mouse_pos,
                                             bool mouse_button_held, RenderSystem* renderer, AudioSystem* audio_system) {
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

    // Calculate gun point world position
    vec2 gun_world_pos = calculate_gun_world_position(player_motion, gunPoint);

    // Direction from gun point to mouse
    vec2 direction = mouse_pos - gun_world_pos;
    float distance_squared = direction.x * direction.x + direction.y * direction.y;
    
    // Normalize direction
    if (distance_squared > 0.000001f) {
        direction = glm::normalize(direction);
        
        // Get/Create weapon component for player
        Weapon weapon;
        if (registry.weapons.has(player)) {
            weapon = registry.weapons.get(player);
        } else {
            weapon = WeaponPrototypes::create_weapon(PLAYER_DEFAULT_SHELL_TYPE);
            registry.weapons.emplace(player, weapon);
        }
        
        shoot_shell(player, gun_world_pos, direction, weapon, PLAYER_SHOOT_SPREAD_DEG, renderer);

        // Set firing cooldown and play sound
        player_shoot_timer_ms = weapon.firing_cooldown_ms;
        if (audio_system != nullptr) {
            audio_system->play_sound("shoot",0.2f);
        }
        if (tutorial_system != nullptr) {
            tutorial_system->onPlayerShot(weapon.shell_proto.type);
        }
    }
}

void ShootingSystem::update_enemy_shooting(float elapsed_ms, Entity player, RenderSystem* renderer) {
    cruiser_shoot_timer_ms -= elapsed_ms;
    if (cruiser_shoot_timer_ms > 0.f) {
        return;
    }

    // Fire one shell from each cruiser towards the player
    for (uint i = 0; i < registry.deadlys.entities.size(); i++) {
        Entity cruiser = registry.deadlys.entities[i];

        // Skip shells
        if (registry.shells.has(cruiser)) {
            continue;
        }
        if (!registry.motions.has(cruiser)) {
            continue;
        }

        // Check if this cruiser has a gun point component
        if (!registry.gunPoints.has(cruiser)) {
            continue;
        }

        // Check if enemy's AABB is touching any screen bounds - disable shooting if so
        if (registry.aabb.has(cruiser)) {
            const AxisAlignedBoundingBox& enemy_aabb = registry.aabb.get(cruiser);
            
            bool touching_left = enemy_aabb.min.x <= 0.f;
            bool touching_right = enemy_aabb.max.x >= window_width_px;
            bool touching_top = enemy_aabb.min.y <= 0.f;
            bool touching_bottom = enemy_aabb.max.y >= window_height_px;
            
            if (touching_left || touching_right || touching_top || touching_bottom) {
                continue;
            }
        }

        Motion& cruiser_motion = registry.motions.get(cruiser);
        GunPoint& gunPoint = registry.gunPoints.get(cruiser);

        // Calculate gun point world position
        vec2 gun_world_pos = calculate_gun_world_position(cruiser_motion, gunPoint);

        // Direction from cruiser gun point to player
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
            if (registry.weapons.has(cruiser)) {
                weapon = registry.weapons.get(cruiser);
            } else {
                weapon = WeaponPrototypes::create_weapon(ENEMY_DEFAULT_SHELL_TYPE);
                registry.weapons.emplace(cruiser, weapon);
            }

            Entity shell = shoot_shell(cruiser, gun_world_pos, direction, weapon, ENEMY_SHOOT_SPREAD_DEG, renderer);

           //  Mark enemy shells as deadly to the player
            registry.deadlys.emplace(shell);
        }
    }
    cruiser_shoot_timer_ms = CRUISER_FIRING_COOLDOWN_MS;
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

    return createShell(renderer, gun_world_pos, shell_velocity, shooter, weapon);
}
