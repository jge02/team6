#pragma once
#include "common.hpp"
#include "tiny_ecs.hpp"
#include "components.hpp"

class AnimationSystem {
public:
    AnimationSystem();
    void update_animation(float elapsed_ms);
};
