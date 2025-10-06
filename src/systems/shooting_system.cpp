#include "shooting_system.hpp"
#include "world_init.hpp"
#include "render_system.hpp"
#include "audio_system.hpp"
#include "tiny_ecs_registry.hpp"
#include "game_config.hpp"
#include <cmath>

using namespace GameConfig;

extern ECSRegistry registry;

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
        float distance = sqrtf(distance_squared);
        direction.x /= distance;
        direction.y /= distance;
        
        shoot_bullet(player, gun_world_pos, direction, PLAYER_BULLET_SPEED, PLAYER_SHOOT_SPREAD_DEG, renderer);

        // Set firing cooldown and play sound
        player_shoot_timer_ms = PLAYER_FIRING_COOLDOWN_MS;
        if (audio_system != nullptr) {
            audio_system->play_sound("shoot");
        }
    }
}

void ShootingSystem::update_enemy_shooting(float elapsed_ms, Entity player, RenderSystem* renderer) {
    cruiser_shoot_timer_ms -= elapsed_ms;
    if (cruiser_shoot_timer_ms > 0.f) {
        return;
    }

    // Fire one bullet from each cruiser towards the player
    for (uint i = 0; i < registry.deadlys.entities.size(); i++) {
        Entity cruiser = registry.deadlys.entities[i];

        // Skip bullets
        if (registry.bullets.has(cruiser)) {
            continue;
        }
        if (!registry.motions.has(cruiser)) {
            continue;
        }

        // Check if this cruiser has a gun point component
        if (!registry.gunPoints.has(cruiser)) {
            continue;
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
            float distance = sqrtf(distance_squared);
            direction.x /= distance;
            direction.y /= distance;

            shoot_bullet(cruiser, gun_world_pos, direction, CRUISER_BULLET_SPEED, ENEMY_SHOOT_SPREAD_DEG, renderer);
            
            // Mark enemy bullets as deadly to the player
            Entity bullet = registry.bullets.entities.back(); // Get the last created bullet
            registry.deadlys.emplace(bullet);
        }
    }
    cruiser_shoot_timer_ms = CRUISER_FIRING_COOLDOWN_MS;
}

void ShootingSystem::shoot_bullet(Entity shooter, vec2 gun_world_pos, vec2 direction,
                                   float speed, float spread_deg, RenderSystem* renderer) {
    // Add random spread to shooting angle
    float spread_radians = (uniform_dist(*rng) * 2.0f - 1.0f) * spread_deg * (M_PI / 180.0f);
    
    // Apply rotation to direction vector
    float cos_spread = cosf(spread_radians);
    float sin_spread = sinf(spread_radians);
    vec2 spread_direction = {
        direction.x * cos_spread - direction.y * sin_spread,
        direction.x * sin_spread + direction.y * cos_spread
    };
    
    vec2 bullet_velocity = { spread_direction.x * speed, spread_direction.y * speed };

    createBullet(renderer, gun_world_pos, bullet_velocity, shooter);
}
