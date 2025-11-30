#include "decision_tree.hpp"


// Node Factory Implementations
DecisionNode* DecisionNode::makeCondition(std::function<bool(const AIComponent&)> cond) {
    DecisionNode* node = new DecisionNode();
    node->type = NodeType::CONDITION;
    node->condition = cond;
    return node;
}

DecisionNode* DecisionNode::makeAction(AIIntent act) {
    DecisionNode* node = new DecisionNode();
    node->type = NodeType::ACTION;
    node->action = act;
    return node;
}

// Tree Evaluation
AIIntent evaluate_tree(DecisionNode* node, const AIComponent& ai) {
    if (node->type == NodeType::ACTION) {
        return node->action;
    }
    else {
        if (node->condition(ai))
            return evaluate_tree(node->trueBranch, ai);
        else
            return evaluate_tree(node->falseBranch, ai);
    }
}

// Free the decision tree nodes recursively
void free_decision_tree(DecisionNode* node) {
    if (node == nullptr) return;
    free_decision_tree(node->trueBranch);
    free_decision_tree(node->falseBranch);
    delete node;
}


// Tree Construction
DecisionNode* build_decision_tree()
{
 
    // Level 1: Top-level threat assessment
    DecisionNode* root = DecisionNode::makeCondition([](const AIComponent& a) {
        return (a.hp_norm < 0.25f) || (a.incoming_threat > 0.7f);
        });


    // Level 2-A: Defensive branch
    DecisionNode* condExtremeThreat = DecisionNode::makeCondition([](const AIComponent& a) {
        return a.incoming_threat > 0.9f;
        });
    condExtremeThreat->trueBranch = DecisionNode::makeAction(AIIntent::DODGE);
    condExtremeThreat->falseBranch = DecisionNode::makeCondition([](const AIComponent& a) {
        return a.hp_norm < 0.15f;
        });
    condExtremeThreat->falseBranch->trueBranch = DecisionNode::makeAction(AIIntent::RETREAT);
    condExtremeThreat->falseBranch->falseBranch = DecisionNode::makeCondition([](const AIComponent& a) {
        return (a.incoming_threat > 0.5f && a.hp_norm < 0.5f);
        });
    condExtremeThreat->falseBranch->falseBranch->trueBranch = DecisionNode::makeAction(AIIntent::RETREAT);
    condExtremeThreat->falseBranch->falseBranch->falseBranch = DecisionNode::makeAction(AIIntent::DODGE);

 
    // Level 2-B/C/D: Offensive branch (safe state)
    DecisionNode* condClose = DecisionNode::makeCondition([](const AIComponent& a) {
        return a.dist_norm < 0.4f;
        });
    condClose->trueBranch = DecisionNode::makeCondition([](const AIComponent& a) {
        return a.hp_norm > 0.5f;
        });
    condClose->trueBranch->trueBranch = DecisionNode::makeAction(AIIntent::CHASE);
    condClose->trueBranch->falseBranch = DecisionNode::makeAction(AIIntent::ATTACK);

    condClose->falseBranch = DecisionNode::makeCondition([](const AIComponent& a) {
        return a.dist_norm < 0.7f;
        });
    condClose->falseBranch->trueBranch = DecisionNode::makeCondition([](const AIComponent& a) {
        return a.hp_norm > 0.6f;
        });
    condClose->falseBranch->trueBranch->trueBranch = DecisionNode::makeAction(AIIntent::ATTACK);
    condClose->falseBranch->trueBranch->falseBranch = DecisionNode::makeAction(AIIntent::CHASE);

    condClose->falseBranch->falseBranch = DecisionNode::makeCondition([](const AIComponent& a) {
        return a.hp_norm > 0.7f;
        });
    condClose->falseBranch->falseBranch->trueBranch = DecisionNode::makeAction(AIIntent::ATTACK);
    condClose->falseBranch->falseBranch->falseBranch = DecisionNode::makeAction(AIIntent::CHASE);

  
    // Connect branches
    root->trueBranch = condExtremeThreat;
    root->falseBranch = condClose;

    return root;
}



/*
====================================================================================
 HOW TO MODIFY OR EXTEND THE DECISION TREE
====================================================================================

1? To ADD a new condition:
--------------------------------
    - Use DecisionNode::makeCondition(...) and pass a lambda function that
      checks your desired AI state variable (from AIComponent).
    - Example:
        DecisionNode* condAggressive = DecisionNode::makeCondition([](const AIComponent& a) {
            return a.player_attack_power > 0.8f;   // Example condition
        });

2? To ADD a new action:
--------------------------------
    - Use DecisionNode::makeAction(AIIntent::<ACTION_NAME>);
    - Example:
        condAggressive->trueBranch = DecisionNode::makeAction(AIIntent::RETREAT);

3? To CONNECT nodes:
--------------------------------
    - Every condition node must have two branches:
        node->trueBranch  = ...;   // If condition == true
        node->falseBranch = ...;   // If condition == false
    - Example:
        condAggressive->trueBranch  = DecisionNode::makeAction(AIIntent::ATTACK);
        condAggressive->falseBranch = DecisionNode::makeAction(AIIntent::CHASE);

4? To INSERT a new decision path:
--------------------------------
    - Find the place in the tree where you want to add logic (e.g. mid-range logic),
      then replace one of the current leaf actions with your new condition node.
    - Example:
        // Replace "ATTACK" leaf with new sub-condition
        condClose->falseBranch->trueBranch->trueBranch = condAggressive;

5? To REMOVE or SIMPLIFY:
--------------------------------
    - Just delete or bypass a node by connecting its parent directly to a child.
      e.g.,  condClose->falseBranch = condClose->falseBranch->trueBranch;

      */