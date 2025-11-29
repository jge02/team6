#pragma once

#include "common.hpp"
#include "components.hpp"
#include "tiny_ecs.hpp"
#include "hud_system.hpp"

// Forward declarations
class RenderSystem;

// System responsible for managing interactive tutorial
// The tutorial creates its own isolated set of entities and manages them independently from the main game.
class TutorialSystem {
public:
    TutorialSystem();

    // Initialize tutorial system
    bool init(RenderSystem* renderer, HUDSystem* hud_system_ptr);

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

    // Get the tutorial player entity
    Entity getTutorialPlayerEntity() const;

    // Handle keyboard input for tutorial
    void handle_key_input(int key, int action, HUDSystem* hud_system);

    // Handle mouse scroll input for tutorial
    void handle_scroll_input(double yoffset, HUDSystem* hud_system);

    // Whether sniper tutorial step is active (used to enable sniper mode input)
    bool isSniperStepActive() const;

    // Event hooks so other systems don't need tutorial-specific logic
    void onPlayerShot(ShellType shell_type);
    void onRicochet();
    void onShellDamage(Entity target, const Shell& shell, bool penetrated, float damage);
    bool shouldPreventEnemyDeath(Entity enemy, Survivable& survivable);
    bool onEnemyKilled(Entity enemy);
    void onTutorialTargetDestroyed(Entity target);

private:
    RenderSystem* renderer;
    HUDSystem* hud_system;
    Entity tutorial_state_entity;
    Entity player_entity;
    Entity progress_text_entity;  // Progress display text entity
    Entity description_text_entity; // Description text entity for shell tutorials
    Entity sniper_target_entity;   // Cached sniper tutorial target
    std::vector<Entity> tutorial_entities;  // All entities created during tutorial

    // Initialize a specific tutorial step
    void initStep(TutorialStep step);

    // Check if current step is completed
    bool checkStepCompletion(const TutorialState& state);

    // Advance to next step
    void advanceToNextStep(TutorialState& state);

    // Create tutorial UI elements
    void createStepInstructions(TutorialStep step);
    void updateProgressDisplay(const TutorialState& state);
    void updateDescriptionDisplay(TutorialStep step);

    // Clean up tutorial entities
    void clearTutorialEntities();

    // Create tutorial-specific entities
    Entity createTutorialTarget(vec2 position, bool require_multiple_hits = false);
    Entity createMovementMarker(vec2 position);
    void equipPlayerWeapon(ShellType type);
};
