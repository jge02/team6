#pragma once

#include "common.hpp"
#include "components.hpp"
#include "tiny_ecs.hpp"

// Forward declarations
class RenderSystem;

// System responsible for managing interactive tutorial
class TutorialSystem {
public:
    TutorialSystem();

    // Initialize tutorial system
    bool init(RenderSystem* renderer);

    // Start a new tutorial session
    void startTutorial();

    // Update tutorial state each frame
    void step(float elapsed_ms);

    // Check if tutorial is currently active
    bool isActive() const;

    // End the tutorial and return to menu
    void endTutorial();

    // Get the tutorial state entity
    Entity getTutorialStateEntity() const;

private:
    RenderSystem* renderer;
    Entity tutorial_state_entity;
    Entity player_entity;
    Entity progress_text_entity;  // Progress display text entity
    std::vector<Entity> tutorial_entities;  // All entities created during tutorial

    // Initialize a specific tutorial step
    void initStep(TutorialStep step);

    // Update logic for each tutorial step
    void updateMovementStep(TutorialState& state, float elapsed_ms);
    void updateAimingStep(TutorialState& state, float elapsed_ms);
    void updateShootingStep(TutorialState& state, float elapsed_ms);
    void updateDodgingStep(TutorialState& state, float elapsed_ms);
    void updateCombatStep(TutorialState& state, float elapsed_ms);

    // Check if current step is completed
    bool checkStepCompletion(const TutorialState& state);

    // Advance to next step
    void advanceToNextStep(TutorialState& state);

    // Create tutorial UI elements
    void createStepInstructions(TutorialStep step);
    void updateProgressDisplay(const TutorialState& state);

    // Clean up tutorial entities
    void clearTutorialEntities();

    // Create tutorial-specific entities
    Entity createTutorialTarget(vec2 position, bool require_multiple_hits = false);
    Entity createMovementMarker(vec2 position);
    void createTutorialEnemies(int count);
};
