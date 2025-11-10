#pragma once
#include "common.hpp"
#include "tiny_ecs.hpp"
#include "components.hpp"

class DamageSkinSystem {
public:
    void update(float elapsed_ms);
private:
    void update_skin(Entity e);
};