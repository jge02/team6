#pragma once

#include <vector>

#include "tiny_ecs_registry.hpp"
#include "common.hpp"

struct DecisionNode;

class AISystem {
public:
    AISystem();
    ~AISystem();
    void update_decision(float elapsed_ms, Entity player);

private:
    float hysteresis(AIIntent candidate, AIIntent last, float bonus) const;

    float eval_attack(const AIComponent& ai) const;
    float eval_retreat(const AIComponent& ai) const;
    float eval_chase(const AIComponent& ai) const;
    float eval_dodge(const AIComponent& ai) const;

    float compute_threat(Entity e, const Motion& motion, Entity& player) const;
    AIIntent rule_based_decision(const AIComponent& ai) const;

    DecisionNode* decision_tree_root;
};