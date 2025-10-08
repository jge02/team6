#pragma once

#include "common.hpp"
#include "tiny_ecs.hpp"
#include "components.hpp"
#include <random>

class InputSystem;

// System responsible for handling entity movement
class MovementSystem {
public:
    MovementSystem(std::default_random_engine* rng);
    
    // Update player movement based on user input
    void update_player_movement(Entity player, InputSystem* input_system, float elapsed_ms,
                                float window_width_px, float window_height_px);

    void update_enemies_movement(float elapsed_ms);
    
private:
    void apply_drag(Motion& motion, float elapsed_ms);
    void enforce_boundaries(Entity entity, Motion& motion, float elapsed_ms,
                           float window_width_px, float window_height_px);
    float general_uniform_distribution(float lower_bound, float upper_bound);

    std::default_random_engine* rng;
    std::uniform_real_distribution<float> uniform_dist;
};
