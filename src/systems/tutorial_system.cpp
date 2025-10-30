#include "tutorial_system.hpp"
#include "render_system.hpp"
#include "world_init.hpp"
#include "tiny_ecs_registry.hpp"
#include <iostream>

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
    std::cout << "========================================" << std::endl;
    std::cout << "Starting interactive tutorial" << std::endl;
    std::cout << "========================================" << std::endl;

    // Clear any existing tutorial data
    clearTutorialEntities();

    // Create tutorial state entity
    tutorial_state_entity = Entity();
    TutorialState& tutorial_state = registry.tutorialStates.emplace(tutorial_state_entity);
    tutorial_state.is_active = true;
    tutorial_state.current_step = TutorialStep::MOVEMENT;
    tutorial_state.step_completed = false;
    tutorial_state.step_timer = 0.f;
    tutorial_state.targets_destroyed = 0;
    tutorial_state.hits_taken = 0;

    // Create player entity at starting position
    vec2 start_pos = {200.f, window_height_px / 2.f};
    player_entity = createPlayer(renderer, start_pos);
    tutorial_entities.push_back(player_entity);

    GunPoint& player_gunPoint = registry.gunPoints.emplace(player_entity);
    player_gunPoint.position = {75.f, 0.f};
    player_gunPoint.angle = 0.f;
    initStep(TutorialStep::MOVEMENT);
}

void TutorialSystem::step(float elapsed_ms) {
    if (!isActive()) return;

    auto& tutorial_state = registry.tutorialStates.get(tutorial_state_entity);
    tutorial_state.step_timer += elapsed_ms;

    // Update current step logic
    switch (tutorial_state.current_step) {
        case TutorialStep::MOVEMENT:
            updateMovementStep(tutorial_state, elapsed_ms);
            break;
        case TutorialStep::SHOOTING:
            updateShootingStep(tutorial_state, elapsed_ms);
            break;
        case TutorialStep::COMBAT:
            updateCombatStep(tutorial_state, elapsed_ms);
            break;
        case TutorialStep::COMPLETED:
            // Tutorial finished, wait for user to exit
            break;
    }

    // Check if step is completed and advance
    if (!tutorial_state.step_completed && checkStepCompletion(tutorial_state)) {
        tutorial_state.step_completed = true;
        std::cout << "========================================" << std::endl;
        std::cout << "Step completed! Advancing to next step..." << std::endl;
        std::cout << "========================================" << std::endl;
        advanceToNextStep(tutorial_state);
    }

    // Update UI
    updateProgressDisplay(tutorial_state);
}

bool TutorialSystem::isActive() const {
    return registry.tutorialStates.has(tutorial_state_entity) &&
           registry.tutorialStates.get(tutorial_state_entity).is_active;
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
    std::cout << "========================================" << std::endl;
    std::cout << "Initializing tutorial step: " << (int)step << std::endl;
    std::cout << "========================================" << std::endl;
    for (auto it = tutorial_entities.begin(); it != tutorial_entities.end(); ) {
        if (*it != player_entity) {
            registry.remove_all_components_of(*it);
            it = tutorial_entities.erase(it);
        } else {
            ++it;
        }
    }

    auto& tutorial_state = registry.tutorialStates.get(tutorial_state_entity);
    tutorial_state.step_timer = 0.f;
    tutorial_state.step_completed = false;
    tutorial_state.targets_destroyed = 0;
    tutorial_state.hits_taken = 0;

    switch (step) {
        case TutorialStep::MOVEMENT: {
            vec2 target_pos = {window_width_px - 300.f, window_height_px / 2.f};
            tutorial_state.target_position = target_pos;
            Entity marker = createMovementMarker(target_pos);
            tutorial_entities.push_back(marker);
            break;
        }
        case TutorialStep::SHOOTING: {
            for (int i = 0; i < 3; i++) {
                vec2 pos = {window_width_px - 400.f, 200.f + i * 200.f};
                Entity target = createTutorialTarget(pos, false);
                tutorial_entities.push_back(target);
            }
            break;
        }
        case TutorialStep::COMBAT: {
            vec2 enemy_pos = {window_width_px - 400.f, window_height_px / 2.f};
            Entity enemy = createCruiser(renderer, enemy_pos);
            tutorial_entities.push_back(enemy);

            if (registry.motions.has(enemy)) {
                Motion& motion = registry.motions.get(enemy);
                motion.velocity = {0.f, 0.f};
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

    createStepInstructions(step);
}

// ============================================
// Step update logic
// ============================================

void TutorialSystem::updateMovementStep(TutorialState& state, float elapsed_ms) {
}

void TutorialSystem::updateAimingStep(TutorialState& state, float elapsed_ms) {
}

void TutorialSystem::updateShootingStep(TutorialState& state, float elapsed_ms) {
}

void TutorialSystem::updateDodgingStep(TutorialState& state, float elapsed_ms) {
}

void TutorialSystem::updateCombatStep(TutorialState& state, float elapsed_ms) {
}

// ============================================
// Step completion and advancement
// ============================================

bool TutorialSystem::checkStepCompletion(const TutorialState& state) {
    switch (state.current_step) {
        case TutorialStep::MOVEMENT: {
            if (registry.motions.has(player_entity)) {
                const Motion& player_motion = registry.motions.get(player_entity);
                vec2 distance = player_motion.position - state.target_position;
                float dist = sqrt(distance.x * distance.x + distance.y * distance.y);
                return dist < 50.f;
            }
            return false;
        }

        case TutorialStep::SHOOTING: {
            return state.targets_destroyed >= 3;
        }

        case TutorialStep::COMBAT: {
            return state.targets_destroyed >= 1;
        }

        case TutorialStep::COMPLETED:
            return true;

        default:
            return false;
    }
}

void TutorialSystem::advanceToNextStep(TutorialState& state) {
    TutorialStep next_step;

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
            instruction = "Step 1: Use WASD to move to the target marker";
            break;
        case TutorialStep::SHOOTING:
            instruction = "Step 2: Left-click to shoot and destroy 3 targets";
            break;
        case TutorialStep::COMBAT:
            instruction = "Step 3: Destroy the enemy cruiser!";
            break;
        case TutorialStep::COMPLETED:
            instruction = "Tutorial Complete! Press ESC to return to menu";
            break;
    }

    std::cout << instruction << std::endl;

    Entity text_entity = Entity();
    Motion& motion = registry.motions.emplace(text_entity);
    motion.position = {window_width_px / 2.f, 50.f};
    motion.scale = {1.0f, 1.0f};

    Text& text = registry.texts.emplace(text_entity);
    text.content = instruction;
    text.color = {1.0f, 1.0f, 1.0f};
    text.scale = 1.0f;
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
            progress_text = "Tutorial Step 1/3 - Movement";
            break;
        case TutorialStep::SHOOTING:
            progress_text = "Tutorial Step 2/3 - Shooting (Targets: " +
                          std::to_string(state.targets_destroyed) + "/3)";
            break;
        case TutorialStep::COMBAT:
            progress_text = "Tutorial Step 3/3 - Combat";
            break;
        case TutorialStep::COMPLETED:
            progress_text = "Tutorial Complete!";
            break;
    }

    if (!registry.texts.has(progress_text_entity)) {
        progress_text_entity = Entity();
        Motion& motion = registry.motions.emplace(progress_text_entity);
        motion.position = {window_width_px / 2.f, 100.f};
        motion.scale = {1.0f, 1.0f};

        Text& text = registry.texts.emplace(progress_text_entity);
        text.content = progress_text;
        text.color = {1.0f, 1.0f, 0.0f};
        text.scale = 0.8f;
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
    for (Entity entity : tutorial_entities) {
        registry.remove_all_components_of(entity);
    }
    tutorial_entities.clear();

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
    motion.scale = vec2{50.f, 50.f};

    TutorialTarget& target = registry.tutorialTargets.emplace(entity);
    target.is_destroyed = false;
    target.hit_count = 0;
    target.hits_required = require_multiple_hits ? 3 : 1;

    Survivable& survivable = registry.survivables.emplace(entity);
    survivable.max_health = 5.f;
    survivable.health = 5.f;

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

    // Create a simple visual marker
    Motion& motion = registry.motions.emplace(entity);
    motion.position = position;
    motion.angle = 0.f;
    motion.velocity = {0.f, 0.f};
    motion.scale = vec2{80.f, 80.f};

    // Use a distinct visual (we can use fish texture with different color)
    registry.renderRequests.insert(
        entity,
        { TEXTURE_ASSET_ID::FISH,
          EFFECT_ASSET_ID::TEXTURED,
          GEOMETRY_BUFFER_ID::SPRITE });

    return entity;
}

void TutorialSystem::createTutorialEnemies(int count) {
    for (int i = 0; i < count; i++) {
        vec2 pos = {window_width_px - 300.f, 200.f + i * 200.f};
        Entity enemy = createCruiser(renderer, pos);
        tutorial_entities.push_back(enemy);
    }
}
