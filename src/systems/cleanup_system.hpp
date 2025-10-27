#pragma once

#include "common.hpp"
#include "tiny_ecs.hpp"
#include "components.hpp"

class AudioSystem;

// System responsible for cleaning up entities (off-screen, expired timers, etc.)
class CleanupSystem {
public:
    CleanupSystem();
    
    void remove_offscreen_entities(float window_width_px, float window_height_px);
    
    // Also handle game restart
    bool process_death_timers(float elapsed_ms, AudioSystem* audio_system);
    
    // Update & remove expired light-up effects
    void update_lightup_effects(float elapsed_ms);

    void update_invincible(float elapsed_ms);
    
private:
    bool should_remove_offscreen(Entity entity, const Motion& motion, 
                                 float window_width_px, float window_height_px) const;
};
