#pragma once
#include "common.hpp"
#include "tiny_ecs.hpp"
#include "components.hpp"

class AttachSystem {
public:
    AttachSystem();
    void update_attachment(float elapsed_ms); 
};
