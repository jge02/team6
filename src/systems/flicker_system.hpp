#pragma once
#include "common.hpp"
#include "tiny_ecs.hpp"
#include "components.hpp"


struct FlickerSystem {
    void update_flicker(float elapsed_ms);
};
