#pragma once
#include "common.hpp"
#include "tiny_ecs.hpp"
#include "components.hpp"

// Decision Tree for AI Intent Selection


// Node types
enum class NodeType { CONDITION, ACTION };

// Tree node structure
struct DecisionNode {
    NodeType type;

    // Condition function (for condition nodes)
    std::function<bool(const AIComponent&)> condition;

    // Child branches
    DecisionNode* trueBranch = nullptr;
    DecisionNode* falseBranch = nullptr;

    // Action value (for action nodes)
    AIIntent action;

    // Factory functions
    static DecisionNode* makeCondition(std::function<bool(const AIComponent&)> cond);
    static DecisionNode* makeAction(AIIntent act);
};

// Evaluate the decision tree recursively
AIIntent evaluate_tree(DecisionNode* node, const AIComponent& ai);

// Build the full decision tree for the AI system
DecisionNode* build_decision_tree();

// Free the decision tree nodes recursively
void free_decision_tree(DecisionNode* node);
