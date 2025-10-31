#include "tutorial_system.hpp"
#include "render_system.hpp"
#include "world_init.hpp"
#include "tiny_ecs_registry.hpp"
#include "game_config.hpp"
#include <iostream>

namespace Tutorial = GameConfig::Tutorial;

TutorialSystem::TutorialSystem()
    : renderer(nullptr)
    , tutorial_state_entity(Entity())
    , player_entity(Entity())
    , progress_text_entity(Entity()) {
}

bool TutorialSystem::init(RenderSystem* renderer_ptr) {
    this->renderer = renderer_ptr;
    return true;
}

void TutorialSystem::startTutorial() {
    // Clear any existing tutorial data
    clearTutorialEntities();

    // Create tutorial state
    tutorial_state_entity = Entity();
    TutorialState& tutorial_state = registry.tutorialStates.emplace(tutorial_state_entity);
    tutorial_state.is_active = true;
    tutorial_state.current_step = TutorialStep::MOVEMENT;
    tutorial_state.step_completed = false;
    tutorial_state.step_timer = 0.f;
    tutorial_state.targets_destroyed = 0;
    tutorial_state.hits_taken = 0;

    // Create player at starting position
    player_entity = createPlayer(renderer, Tutorial::PLAYER_START_POS);
    tutorial_entities.push_back(player_entity);

    // Initialize player gun point
    GunPoint& player_gunPoint = registry.gunPoints.emplace(player_entity);
    player_gunPoint.position = Tutorial::PLAYER_GUNPOINT_POS;
    player_gunPoint.angle = 0.f;

    // Start the first tutorial step
    initStep(TutorialStep::MOVEMENT);
}

void TutorialSystem::step(float elapsed_ms) {
    if (!isActive()) {
        return;
    }

    // Safety check: tutorial state still exists
    if (!registry.tutorialStates.has(tutorial_state_entity)) {
        return;
    }

    auto& tutorial_state = registry.tutorialStates.get(tutorial_state_entity);
    tutorial_state.step_timer += elapsed_ms;

    // Check if step is completed and advance
    if (!tutorial_state.step_completed && checkStepCompletion(tutorial_state)) {
        tutorial_state.step_completed = true;
        advanceToNextStep(tutorial_state);
    }

    // Update UI
    updateProgressDisplay(tutorial_state);
}

bool TutorialSystem::isActive() const {
    // Check if tutorial state exists and is active
    if (!registry.tutorialStates.has(tutorial_state_entity)) {
        return false;
    }
    return registry.tutorialStates.get(tutorial_state_entity).is_active;
}

void TutorialSystem::endTutorial() {
    if (isActive()) {
        auto& tutorial_state = registry.tutorialStates.get(tutorial_state_entity);
        tutorial_state.is_active = false;
    }
    clearTutorialEntities();
}

Entity TutorialSystem::getTutorialStateEntity() const {
    return tutorial_state_entity;
}

// ============================================
// Step initialization
// ============================================

void TutorialSystem::initStep(TutorialStep step) {
    // Clean up entities from previous step (except player)
    for (auto it = tutorial_entities.begin(); it != tutorial_entities.end(); ) {
        if (*it != player_entity) {
            registry.remove_all_components_of(*it);
            it = tutorial_entities.erase(it);
        } else {
            ++it;
        }
    }

    // Reset step state
    auto& tutorial_state = registry.tutorialStates.get(tutorial_state_entity);
    tutorial_state.step_timer = 0.f;
    tutorial_state.step_completed = false;
    tutorial_state.targets_destroyed = 0;
    tutorial_state.hits_taken = 0;

    // Create step-specific entities
    switch (step) {
        case TutorialStep::MOVEMENT: {
            vec2 target_pos = {Tutorial::MOVEMENT_TARGET_X, ::window_height_px / 2.f};
            tutorial_state.target_position = target_pos;
            Entity marker = createMovementMarker(target_pos);
            tutorial_entities.push_back(marker);
            break;
        }
        case TutorialStep::SHOOTING: {
            for (int i = 0; i < Tutorial::SHOOTING_TARGETS_REQUIRED; i++) {
                vec2 pos = {Tutorial::TARGET_SPAWN_X, Tutorial::TARGET_SPAWN_Y_START + i * Tutorial::TARGET_SPAWN_Y_SPACING};
                Entity target = createTutorialTarget(pos, false);
                tutorial_entities.push_back(target);
            }
            break;
        }
        case TutorialStep::COMBAT: {
            vec2 enemy_pos = {Tutorial::ENEMY_SPAWN_X, ::window_height_px / 2.f};
            Entity enemy = createCruiser(renderer, enemy_pos);
            tutorial_entities.push_back(enemy);

            // Make enemy stationary by removing movement/AI components
            if (registry.motions.has(enemy)) {
                registry.motions.get(enemy).velocity = {0.f, 0.f};
            }
            if (registry.aiComponents.has(enemy)) {
                registry.aiComponents.remove(enemy);
            }
            if (registry.curveMotions.has(enemy)) {
                registry.curveMotions.remove(enemy);
            }
            break;
        }
        case TutorialStep::COMPLETED:
            break;
    }

    // Create UI instructions for this step
    createStepInstructions(step);
}

// ============================================
// Step completion and advancement
// ============================================

bool TutorialSystem::checkStepCompletion(const TutorialState& state) {
    switch (state.current_step) {
        case TutorialStep::MOVEMENT: {
            
            if (!registry.motions.has(player_entity)) {
                return false;
            }
            const Motion& player_motion = registry.motions.get(player_entity);
            vec2 distance = player_motion.position - state.target_position;
            
            float dist_sq = distance.x * distance.x + distance.y * distance.y;
            return dist_sq < Tutorial::MOVEMENT_COMPLETION_DISTANCE_SQ;
        }

        case TutorialStep::SHOOTING: {
            return state.targets_destroyed >= Tutorial::SHOOTING_TARGETS_REQUIRED;
        }

        case TutorialStep::COMBAT: {
            return state.targets_destroyed >= Tutorial::COMBAT_ENEMIES_REQUIRED;
        }

        case TutorialStep::COMPLETED:
            return true;

        default:
            return false;
    }
}

void TutorialSystem::advanceToNextStep(TutorialState& state) {
    TutorialStep next_step = TutorialStep::COMPLETED; // init to final step as default

    switch (state.current_step) {
        case TutorialStep::MOVEMENT:
            next_step = TutorialStep::SHOOTING;
            break;
        case TutorialStep::SHOOTING:
            next_step = TutorialStep::COMBAT;
            break;
        case TutorialStep::COMBAT:
            next_step = TutorialStep::COMPLETED;
            break;
        case TutorialStep::COMPLETED:
            return;
    }

    state.current_step = next_step;
    initStep(next_step);
}

// ============================================
// UI and display
// ============================================

void TutorialSystem::createStepInstructions(TutorialStep step) {
    const char* instruction = "";

    switch (step) {
        case TutorialStep::MOVEMENT:
            instruction = Tutorial::MOVEMENT_INSTRUCTION;
            break;
        case TutorialStep::SHOOTING:
            instruction = Tutorial::SHOOTING_INSTRUCTION;
            break;
        case TutorialStep::COMBAT:
            instruction = Tutorial::COMBAT_INSTRUCTION;
            break;
        case TutorialStep::COMPLETED:
            instruction = Tutorial::COMPLETED_INSTRUCTION;
            break;
    }

    // Create instruction text
    Entity text_entity = Entity();
    Motion& motion = registry.motions.emplace(text_entity);
    motion.position = Tutorial::INSTRUCTION_TEXT_POS;
    motion.scale = {1.0f, 1.0f};

    Text& text = registry.texts.emplace(text_entity);
    text.content = instruction;
    text.color = Tutorial::INSTRUCTION_TEXT_COLOR;
    text.scale = Tutorial::INSTRUCTION_TEXT_SCALE;
    text.centered = true;

    RenderRequest& render_request = registry.renderRequests.emplace(text_entity);
    render_request.used_texture = TEXTURE_ASSET_ID::FONT_ATLAS;
    render_request.used_effect = EFFECT_ASSET_ID::TEXT;

    tutorial_entities.push_back(text_entity);
}

void TutorialSystem::updateProgressDisplay(const TutorialState& state) {
    std::string progress_text = "";

    switch (state.current_step) {
        case TutorialStep::MOVEMENT:
            progress_text = Tutorial::MOVEMENT_PROGRESS;
            break;
        case TutorialStep::SHOOTING:
            progress_text = std::string(Tutorial::SHOOTING_PROGRESS_PREFIX) +
                          std::to_string(state.targets_destroyed) + "/" +
                          std::to_string(Tutorial::SHOOTING_TARGETS_REQUIRED) + ")";
            break;
        case TutorialStep::COMBAT:
            progress_text = Tutorial::COMBAT_PROGRESS;
            break;
        case TutorialStep::COMPLETED:
            progress_text = Tutorial::COMPLETED_PROGRESS;
            break;
    }

    if (!registry.texts.has(progress_text_entity)) {
        progress_text_entity = Entity();
        Motion& motion = registry.motions.emplace(progress_text_entity);
        motion.position = Tutorial::PROGRESS_TEXT_POS;
        motion.scale = {1.0f, 1.0f};

        Text& text = registry.texts.emplace(progress_text_entity);
        text.content = progress_text;
        text.color = Tutorial::PROGRESS_TEXT_COLOR;
        text.scale = Tutorial::PROGRESS_TEXT_SCALE;
        text.centered = true;

        RenderRequest& render_request = registry.renderRequests.emplace(progress_text_entity);
        render_request.used_texture = TEXTURE_ASSET_ID::FONT_ATLAS;
        render_request.used_effect = EFFECT_ASSET_ID::TEXT;

        tutorial_entities.push_back(progress_text_entity);
    } else {
        Text& text = registry.texts.get(progress_text_entity);
        text.content = progress_text;
    }
}

// ============================================
// Helper functions
// ============================================

void TutorialSystem::clearTutorialEntities() {
    // Safely remove all tutorial entities
    for (Entity entity : tutorial_entities) {
        // Validate entity still has components before removal
        if (registry.renderRequests.has(entity) || registry.motions.has(entity)) {
            registry.remove_all_components_of(entity);
        }
    }
    tutorial_entities.clear();

    // Remove tutorial state if it exists
    if (registry.tutorialStates.has(tutorial_state_entity)) {
        registry.tutorialStates.remove(tutorial_state_entity);
    }
}

Entity TutorialSystem::createTutorialTarget(vec2 position, bool require_multiple_hits) {
    Entity entity = Entity();

    Mesh& mesh = renderer->getMesh(GEOMETRY_BUFFER_ID::SPRITE);
    registry.meshPtrs.emplace(entity, &mesh);

    Motion& motion = registry.motions.emplace(entity);
    motion.position = position;
    motion.angle = 0.f;
    motion.velocity = {0.f, 0.f};
    motion.scale = Tutorial::TARGET_SCALE;

    TutorialTarget& target = registry.tutorialTargets.emplace(entity);
    target.is_destroyed = false;
    target.hit_count = 0;
    target.hits_required = require_multiple_hits ? 3 : 1;

    Survivable& survivable = registry.survivables.emplace(entity);
    survivable.max_health = Tutorial::TARGET_HEALTH;
    survivable.health = Tutorial::TARGET_HEALTH;

    if (mesh.vertices.size() > 0 && mesh.vertex_indices.size() > 0) {
        MeshBoundingBox bbox = generateMeshBoundingBox(mesh.vertices, mesh.vertex_indices);
        registry.meshBoundingBoxes.emplace(entity, bbox);
        registry.aabb.emplace(entity);
    }

    registry.renderRequests.insert(
        entity,
        { TEXTURE_ASSET_ID::FISH,
          EFFECT_ASSET_ID::TEXTURED,
          GEOMETRY_BUFFER_ID::SPRITE });

    return entity;
}

Entity TutorialSystem::createMovementMarker(vec2 position) {
    Entity entity = Entity();

    // Create a visual marker for the player to move toward
    Motion& motion = registry.motions.emplace(entity);
    motion.position = position;
    motion.angle = 0.f;
    motion.velocity = {0.f, 0.f};
    motion.scale = Tutorial::MARKER_SCALE;

    // Use a distinct visual (using fish texture as marker)
    registry.renderRequests.insert(
        entity,
        { TEXTURE_ASSET_ID::FISH,
          EFFECT_ASSET_ID::TEXTURED,
          GEOMETRY_BUFFER_ID::SPRITE });

    return entity;
}
