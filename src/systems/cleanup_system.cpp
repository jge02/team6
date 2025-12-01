#include "cleanup_system.hpp"
#include "audio_system.hpp"
#include "tiny_ecs_registry.hpp"
#include "game_config.hpp"
#include <cmath>

extern ECSRegistry registry;

CleanupSystem::CleanupSystem() {}

void CleanupSystem::remove_offscreen_entities(float window_width_px, float window_height_px)
{
    auto &motions_registry = registry.motions;

    // Remove entities that leave the screen at the bottom
    // Iterate backwards to be able to remove without interfering with the next object to visit
    // (the containers exchange the last element with the current)
    for (int i = (int)motions_registry.components.size() - 1; i >= 0; --i)
    {
        Motion &motion = motions_registry.components[i];
        Entity entity = motions_registry.entities[i];

        // Don't remove player
        if (registry.players.has(entity))
        {
            continue;
        }

        // Don't remove particle emitters; they can sit slightly offscreen (e.g. thrusters)
        if (registry.particleEmitters.has(entity))
        {
            continue;
        }

        // Remove if off any edge
        bool should_remove = motion.position.x + 2 * abs(motion.scale.x) < 0.f ||
                             motion.position.x - 2 * abs(motion.scale.x) > window_width_px ||
                             motion.position.y + 2 * abs(motion.scale.y) < 0.f ||
                             motion.position.y - 2 * abs(motion.scale.y) > window_height_px;

        if (should_remove)
        {
            registry.remove_all_components_of(entity);
        }
    }
}

bool CleanupSystem::process_death_timers(float elapsed_ms, AudioSystem *audio_system)
{
    bool should_restart = false;

    assert(registry.screenStates.components.size() <= 1);
    ScreenState &screen = registry.screenStates.components[0];

    float min_counter_ms = PLAYER_DEATH_TIMER_MS;
    for (int i = (int)registry.deathTimers.entities.size() - 1; i >= 0; --i)
    {
        Entity entity = registry.deathTimers.entities[i];
        if (!registry.deathTimers.has(entity))
            continue;

        DeathTimer &counter = registry.deathTimers.get(entity);
        counter.counter_ms -= elapsed_ms;
        if (counter.counter_ms < min_counter_ms)
        {
            min_counter_ms = counter.counter_ms;
        }

        // restart the game once the death timer expired
        if (counter.counter_ms < 0)
        {
            registry.deathTimers.remove(entity);
            screen.darken_screen_factor = 0;
            should_restart = true;
        }
    }

    // reduce window brightness if the player is dying
    screen.darken_screen_factor = 1 - min_counter_ms / 3000;

    return should_restart;
}

void CleanupSystem::update_lightup_effects(float elapsed_ms)
{
    for (int i = (int)registry.lightUps.components.size() - 1; i >= 0; --i)
    {
        LightUp &lightUp = registry.lightUps.components[i];
        lightUp.counter_ms -= elapsed_ms;

        if (lightUp.counter_ms <= 0.f)
        {
            Entity entity = registry.lightUps.entities[i];
            registry.lightUps.remove(entity);

            // Reset color back to normal if entity still has a color component
            if (registry.colors.has(entity))
            {
                // Reset to alive color for player, remove color for other entities
                if (registry.players.has(entity))
                {
                    registry.colors.get(entity) = GameConfig::PLAYER_ALIVE_COLOR;
                }
                else
                {
                    registry.colors.remove(entity);
                }
            }
        }
    }
}
void CleanupSystem::update_invincible(float elapsed_ms) {
    for (int i = (int)registry.invincibles.entities.size() - 1; i >= 0; --i) {
        Entity entity = registry.invincibles.entities[i];
        if (!registry.invincibles.has(entity))
            continue;
        Invincible& inv = registry.invincibles.get(entity);
        if (!inv.enabled)
            continue;

        if (inv.permanent) {
            // Keep timer running so shader animation never freezes
            inv.timer_ms += elapsed_ms;
            if (inv.timer_ms > inv.duration_ms)
                inv.timer_ms = fmod(inv.timer_ms, inv.duration_ms);
        } else {
            inv.timer_ms -= elapsed_ms;
            if (inv.timer_ms <= 0.f) {
                inv.enabled = false;
                inv.timer_ms = 0.f;
                printf("[Invincible] Player invincibility expired.\n");
            }
        }
    }
}

void CleanupSystem::update_hit_flashes(float elapsed_ms) {
    for (int i = (int)registry.hitFlashes.entities.size() - 1; i >= 0; --i) {
        Entity e = registry.hitFlashes.entities[i];
        if (!registry.hitFlashes.has(e))
            continue;
        HitFlash& hf = registry.hitFlashes.get(e);
        hf.timer_ms += elapsed_ms;
        if (hf.timer_ms >= hf.duration_ms) {
            registry.hitFlashes.remove(e);
        }
    }
}

void CleanupSystem::update_destroy_on_anim_end()
{
  
    for (int i = (int)registry.destroyOnAnimEnd.components.size() - 1; i >= 0; --i)
    {
        Entity e = registry.destroyOnAnimEnd.entities[i];

        if (!registry.spriteSheets.has(e)) {
            registry.remove_all_components_of(e);
            continue;
        }

        const auto& ss = registry.spriteSheets.get(e);

        if (!ss.loop && !ss.playing) {
            registry.remove_all_components_of(e);
        }
    }
}

void CleanupSystem::remove_slow_shells()
{
    for (int i = (int)registry.shells.entities.size() - 1; i >= 0; --i)
    {
        Entity entity = registry.shells.entities[i];
        
        if (!registry.motions.has(entity))
            continue;
        
        Motion& motion = registry.motions.get(entity);
        float speed = glm::length(motion.velocity);
        
        if (speed < GameConfig::SHELL_CLEANUP_SPEED)
        {
            registry.remove_all_components_of(entity);
        }
    }
}

