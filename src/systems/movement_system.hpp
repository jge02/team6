#pragma once

#include "common.hpp"
#include "tiny_ecs.hpp"
#include "components.hpp"

class InputSystem;

// System responsible for handling entity movement
class MovementSystem {
public:
    MovementSystem();
    
    // Update player movement based on user input
    void update_player_movement(Entity player, InputSystem* input_system, float elapsed_ms,
                                float window_width_px, float window_height_px);

    void update_enemies_movement(Entity enemy, float elapsed_ms, float window_width_px, float window_height_px);
    
private:
    void apply_drag(Motion& motion, float elapsed_ms);
    void enforce_boundaries(Entity entity, Motion& motion, float elapsed_ms,
                           float window_width_px, float window_height_px);
};
