#pragma once
#include "common.hpp"
#include "tiny_ecs.hpp"
#include "components.hpp"

class HealthBarSystem {
public:
    HealthBarSystem();
    void update(float elapsed_ms);

private:
    Entity create_bar_entity(Entity owner, const HealthBar& hb);
};
