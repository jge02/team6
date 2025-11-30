#include "tutorial_system.hpp"
#include "render_system.hpp"
#include "world_init.hpp"
#include "tiny_ecs_registry.hpp"
#include "game_config.hpp"
#include <iostream>
#include <cmath>
#include <sstream>
#include <iomanip>

namespace Tutorial = GameConfig::Tutorial;


TutorialSystem::TutorialSystem()
    : renderer(nullptr)
    , hud_system(nullptr)
    , tutorial_state_entity(Entity())
    , player_entity(Entity())
    , progress_text_entity(Entity())
    , description_text_entity(Entity())
    , sniper_target_entity(Entity()) {
}

bool TutorialSystem::init(RenderSystem* renderer_ptr, HUDSystem* hud_system_ptr) {
    this->renderer = renderer_ptr;
    this->hud_system = hud_system_ptr;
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
    tutorial_state.he_penetrations = 0;
    tutorial_state.he_splashes = 0;
    tutorial_state.bullet_kills = 0;
    tutorial_state.sniper_kills = 0;
    tutorial_state.ricochets = 0;
    tutorial_state.heavy_armor_kills = 0;
    tutorial_state.sniper_last_hit_was_sniper = false;
    tutorial_state.drift_hold_time_ms = 0.f;
    sniper_target_entity = Entity();

    // Create player at starting position
    player_entity = createPlayer(renderer, Tutorial::PLAYER_START_POS);
    tutorial_entities.push_back(player_entity);

    // Give the tutorial player a very large amount of health so they don't die during exercises
    if (registry.survivables.has(player_entity)) {
        Survivable& s = registry.survivables.get(player_entity);
        s.max_health = 9999.f;
        s.health = 9999.f;
    }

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
    
    // Handle step transition animation
    if (tutorial_state.in_step_transition) {
        tutorial_state.transition_timer_ms += elapsed_ms;
        
        // Update player position during transition (smooth movement to left)
        if (registry.motions.has(player_entity)) {
            Motion& player_motion = registry.motions.get(player_entity);
            float transition_progress = std::min(1.f, tutorial_state.transition_timer_ms / tutorial_state.TRANSITION_DURATION_MS);
            
            // Smooth interpolation using ease-in-out (cubic)
            float t = transition_progress;
            float eased_t = t < 0.5f ? 4 * t * t * t : 1 - pow(-2 * t + 2, 3) / 2;
            
            // Interpolate from current position to target position
            vec2 target_pos = GameConfig::Tutorial::PLAYER_START_POS;
            player_motion.position = tutorial_state.transition_start_pos + (target_pos - tutorial_state.transition_start_pos) * eased_t;
            player_motion.velocity = {0.f, 0.f};  // Disable movement during transition
        }
        
        // Check if transition is complete
        if (tutorial_state.transition_timer_ms >= tutorial_state.TRANSITION_DURATION_MS) {
            tutorial_state.in_step_transition = false;
            tutorial_state.transition_just_completed = true;  // Flag that transition just completed
            // Initialize the new step after transition completes
            initStep(tutorial_state.current_step);
        }
        return;  // Skip other updates during transition
    }
    
    tutorial_state.step_timer += elapsed_ms;

    if (tutorial_state.current_step == TutorialStep::DRIFT_TUTORIAL) {
        bool drifting = registry.driftings.has(player_entity);
        bool moving_with_input = false;
        if (drifting && registry.motions.has(player_entity)) {
            const Motion& motion = registry.motions.get(player_entity);
            float speed_sq = motion.velocity.x * motion.velocity.x + motion.velocity.y * motion.velocity.y;
            moving_with_input = speed_sq > 1.f;
        }

        if (drifting && moving_with_input) {
            tutorial_state.drift_hold_time_ms = std::min(
                Tutorial::DRIFT_HOLD_REQUIRED_MS,
                tutorial_state.drift_hold_time_ms + elapsed_ms);
        } else {
            tutorial_state.drift_hold_time_ms = 0.f;
        }
    }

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

Entity TutorialSystem::getTutorialPlayerEntity() const {
    return player_entity;
}

void TutorialSystem::equipPlayerWeapon(ShellType type) {
    Weapon new_weapon = WeaponPrototypes::create_weapon(type);

    if (registry.weapons.has(player_entity)) {
        registry.weapons.get(player_entity) = new_weapon;
    } else {
        registry.weapons.emplace(player_entity, new_weapon);
    }

    if (hud_system != nullptr) {
        hud_system->update_shell_type_display(type);
    }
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

    // Clear all shells (projectiles) from the previous step
    while (!registry.shells.entities.empty()) {
        Entity shell_entity = registry.shells.entities.back();
        if (registry.shells.has(shell_entity)) {
            registry.remove_all_components_of(shell_entity);
        } else {
            registry.shells.entities.pop_back();
        }
    }

    // Reset player position to the left side of the screen
    if (registry.motions.has(player_entity)) {
        Motion& player_motion = registry.motions.get(player_entity);
        player_motion.position = Tutorial::PLAYER_START_POS;
        player_motion.velocity = {0.f, 0.f};
    }

    // Reset step state
    auto& tutorial_state = registry.tutorialStates.get(tutorial_state_entity);
    tutorial_state.step_timer = 0.f;
    tutorial_state.step_completed = false;
    tutorial_state.targets_destroyed = 0;
    tutorial_state.hits_taken = 0;
    tutorial_state.he_penetrations = 0;
    tutorial_state.he_splashes = 0;
    tutorial_state.bullet_kills = 0;
    tutorial_state.sniper_kills = 0;
    tutorial_state.ricochets = 0;
    tutorial_state.heavy_armor_kills = 0;
    tutorial_state.switch_ap_shots = 0;
    tutorial_state.switch_he_shots = 0;
    tutorial_state.switch_bullet_shots = 0;
    tutorial_state.sniper_last_hit_was_sniper = false;
    tutorial_state.drift_hold_time_ms = 0.f;
    sniper_target_entity = Entity();

    // Create step-specific entities
    switch (step) {
        case TutorialStep::MOVEMENT: {
            vec2 target_pos = {Tutorial::MOVEMENT_TARGET_X, ::window_height_px / 2.f};
            tutorial_state.target_position = target_pos;
            Entity marker = createMovementMarker(target_pos);
            tutorial_entities.push_back(marker);
            break;
        }
        case TutorialStep::DRIFT_TUTORIAL: {
            // No special setup required; player already has drift controls.
            break;
        }
        case TutorialStep::SNIPER_TUTORIAL: {
            equipPlayerWeapon(ShellType::HE);
            vec2 target_pos = {Tutorial::ENEMY_SPAWN_X, ::window_height_px / 2.f};
            Entity sniper_target = createCruiser_1(renderer, target_pos);
            tutorial_entities.push_back(sniper_target);
            registry.tutorialEntities.emplace(sniper_target);

            if (registry.survivables.has(sniper_target)) {
                Survivable& survivable = registry.survivables.get(sniper_target);
                survivable.max_health = Tutorial::SNIPER_TARGET_HEALTH;
                survivable.health = Tutorial::SNIPER_TARGET_HEALTH;
            }

            if (registry.motions.has(sniper_target)) {
                registry.motions.get(sniper_target).velocity = {0.f, 0.f};
            }
            if (registry.aiComponents.has(sniper_target)) {
                registry.aiComponents.remove(sniper_target);
            }
            if (registry.curveMotions.has(sniper_target)) {
                registry.curveMotions.remove(sniper_target);
            }

            sniper_target_entity = sniper_target;
            break;
        }
        case TutorialStep::SWITCH_AMMO_TUTORIAL: {
            // Ensure player has a weapon component so they can fire
            if (!registry.weapons.has(player_entity)) {
                registry.weapons.emplace(player_entity, WeaponPrototypes::create_weapon(GameConfig::PLAYER_DEFAULT_SHELL_TYPE));
            }
            // Counters for shots are reset in the common reset section above
            break;
        }
        // (Shooting and Combat steps removed)
        case TutorialStep::AP_TUTORIAL: {
            // Force player to use AP shells
            equipPlayerWeapon(ShellType::AP);
            vec2 cruiser_pos = {::window_width_px / 2.f, ::window_height_px / 2.f};
            Entity cruiser = createCruiser_1(renderer, cruiser_pos);
            tutorial_entities.push_back(cruiser);
            registry.tutorialEntities.emplace(cruiser);

            if (registry.motions.has(cruiser)) {
                registry.motions.get(cruiser).velocity = {0.f, 0.f};
            }
            if (registry.aiComponents.has(cruiser)) {
                registry.aiComponents.remove(cruiser);
            }
            if (registry.curveMotions.has(cruiser)) {
                registry.curveMotions.remove(cruiser);
            }
            break;
        }
        case TutorialStep::HE_TUTORIAL: {
            // Force player to use HE shells
            equipPlayerWeapon(ShellType::HE);
            // Create a single Cruiser with high health for practicing HE mechanics
            vec2 cruiser_pos = {Tutorial::ENEMY_SPAWN_X, ::window_height_px / 2.f};
            Entity cruiser = createCruiser_1(renderer, cruiser_pos);
            tutorial_entities.push_back(cruiser);
            registry.tutorialEntities.emplace(cruiser);
            
            // Give the Cruiser very high health so it survives until objectives are met
            if (registry.survivables.has(cruiser)) {
                Survivable& survivable = registry.survivables.get(cruiser);
                survivable.max_health = 1000.f;
                survivable.health = 1000.f;
            }
            
            // Make cruiser stationary
            if (registry.motions.has(cruiser)) {
                registry.motions.get(cruiser).velocity = {0.f, 0.f};
            }
            if (registry.aiComponents.has(cruiser)) {
                registry.aiComponents.remove(cruiser);
            }
            if (registry.curveMotions.has(cruiser)) {
                registry.curveMotions.remove(cruiser);
            }
            break;
        }
        case TutorialStep::BULLET_TUTORIAL: {
            // Force player to use Bullet shells
            equipPlayerWeapon(ShellType::Bullet);
            // Create 4 helldogs for bullet tutorial
            for (int i = 0; i < Tutorial::BULLET_HELLDOGS_REQUIRED; i++) {
                vec2 pos = {Tutorial::BULLET_HELLDOG_SPAWN_X, Tutorial::BULLET_HELLDOG_Y_START + i * Tutorial::BULLET_HELLDOG_Y_SPACING};
                Entity helldog = createHellDog(renderer, pos);
                tutorial_entities.push_back(helldog);
                registry.tutorialEntities.emplace(helldog);
                
                // Make helldogs stationary
                if (registry.motions.has(helldog)) {
                    registry.motions.get(helldog).velocity = {0.f, 0.f};
                }
                if (registry.aiComponents.has(helldog)) {
                    registry.aiComponents.remove(helldog);
                }
                if (registry.curveMotions.has(helldog)) {
                    registry.curveMotions.remove(helldog);
                }
            }
            break;
        }
        case TutorialStep::RICOCHET_TUTORIAL: {
            // Force player to use AP shells (can ricochet)
            equipPlayerWeapon(ShellType::AP);
            // Create a single Cruiser for ricochet practice
            vec2 cruiser_pos = {Tutorial::ENEMY_SPAWN_X, ::window_height_px / 2.f};
            Entity cruiser = createCruiser_1(renderer, cruiser_pos);
            tutorial_entities.push_back(cruiser);
            registry.tutorialEntities.emplace(cruiser);
            
            // Give the Cruiser very high health so it survives ricochet practice
            if (registry.survivables.has(cruiser)) {
                Survivable& survivable = registry.survivables.get(cruiser);
                survivable.max_health = 1000.f;
                survivable.health = 1000.f;
            }
            
            // Make cruiser stationary
            if (registry.motions.has(cruiser)) {
                registry.motions.get(cruiser).velocity = {0.f, 0.f};
            }
            if (registry.aiComponents.has(cruiser)) {
                registry.aiComponents.remove(cruiser);
            }
            if (registry.curveMotions.has(cruiser)) {
                registry.curveMotions.remove(cruiser);
            }
            break;
        }
        case TutorialStep::PENETRATION_TUTORIAL: {
            // Allow player to switch between AP and Bullet only
            // Start with Bullet to demonstrate it can't penetrate
            equipPlayerWeapon(ShellType::Bullet);
            // Create a heavy armored Cruiser
            vec2 cruiser_pos = {Tutorial::ENEMY_SPAWN_X, ::window_height_px / 2.f};
            Entity cruiser = createCruiser_1(renderer, cruiser_pos);
            tutorial_entities.push_back(cruiser);
            registry.tutorialEntities.emplace(cruiser);
            
            // Set heavy armor thickness
            if (registry.armors.has(cruiser)) {
                Armor& armor = registry.armors.get(cruiser);
                armor.thickness = Tutorial::HEAVY_ARMOR_THICKNESS;
            } else {
                Armor& armor = registry.armors.emplace(cruiser);
                armor.thickness = Tutorial::HEAVY_ARMOR_THICKNESS;
            }
            
            // Make cruiser stationary
            if (registry.motions.has(cruiser)) {
                registry.motions.get(cruiser).velocity = {0.f, 0.f};
            }
            if (registry.aiComponents.has(cruiser)) {
                registry.aiComponents.remove(cruiser);
            }
            if (registry.curveMotions.has(cruiser)) {
                registry.curveMotions.remove(cruiser);
            }
            break;
        }
        case TutorialStep::COMPLETED:
            break;
    }

    // Create UI instructions for this step
    createStepInstructions(step);
    updateDescriptionDisplay(step);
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

        case TutorialStep::DRIFT_TUTORIAL: {
            return state.drift_hold_time_ms >= Tutorial::DRIFT_HOLD_REQUIRED_MS;
        }

        // (Shooting and Combat steps removed)
        
        case TutorialStep::AP_TUTORIAL: {
            return state.targets_destroyed >= Tutorial::AP_CRUISERS_REQUIRED;
        }
        case TutorialStep::SWITCH_AMMO_TUTORIAL: {
            return state.switch_ap_shots >= Tutorial::SWITCH_AMMO_REQUIRED_SHOTS &&
                   state.switch_he_shots >= Tutorial::SWITCH_AMMO_REQUIRED_SHOTS &&
                   state.switch_bullet_shots >= Tutorial::SWITCH_AMMO_REQUIRED_SHOTS;
        }
        
        case TutorialStep::HE_TUTORIAL: {
            return state.he_penetrations >= Tutorial::HE_PENETRATIONS_REQUIRED && 
                   state.he_splashes >= Tutorial::HE_SPLASHES_REQUIRED;
        }

        case TutorialStep::SNIPER_TUTORIAL: {
            return state.sniper_kills >= Tutorial::SNIPER_KILLS_REQUIRED;
        }
        
        case TutorialStep::BULLET_TUTORIAL: {
            return state.bullet_kills >= Tutorial::BULLET_HELLDOGS_REQUIRED;
        }
        
        case TutorialStep::RICOCHET_TUTORIAL: {
            return state.ricochets >= Tutorial::RICOCHET_REQUIRED;
        }
        
        case TutorialStep::PENETRATION_TUTORIAL: {
            return state.heavy_armor_kills >= Tutorial::HEAVY_ARMOR_KILLS_REQUIRED;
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
            // Advance from movement to drift tutorial
            next_step = TutorialStep::DRIFT_TUTORIAL;
            break;
        case TutorialStep::DRIFT_TUTORIAL:
            next_step = TutorialStep::SWITCH_AMMO_TUTORIAL;
            break;
        case TutorialStep::SWITCH_AMMO_TUTORIAL:
            next_step = TutorialStep::AP_TUTORIAL;
            break;
        case TutorialStep::AP_TUTORIAL:
            next_step = TutorialStep::HE_TUTORIAL;
            break;
        case TutorialStep::HE_TUTORIAL:
            next_step = TutorialStep::SNIPER_TUTORIAL;
            break;
        case TutorialStep::SNIPER_TUTORIAL:
            next_step = TutorialStep::BULLET_TUTORIAL;
            break;
        case TutorialStep::BULLET_TUTORIAL:
            next_step = TutorialStep::RICOCHET_TUTORIAL;
            break;
        case TutorialStep::RICOCHET_TUTORIAL:
            next_step = TutorialStep::PENETRATION_TUTORIAL;
            break;
        case TutorialStep::PENETRATION_TUTORIAL:
            next_step = TutorialStep::COMPLETED;
            break;
        case TutorialStep::COMPLETED:
            return;
    }

    // Start step transition animation
    state.in_step_transition = true;
    state.transition_timer_ms = 0.f;
    if (registry.motions.has(player_entity)) {
        state.transition_start_pos = registry.motions.get(player_entity).position;
    }
    state.current_step = next_step;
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
        case TutorialStep::DRIFT_TUTORIAL:
            instruction = Tutorial::DRIFT_INSTRUCTION;
            break;
        case TutorialStep::SWITCH_AMMO_TUTORIAL:
            instruction = Tutorial::SWITCH_AMMO_INSTRUCTION;
            break;
        // (Shooting and Combat instructions removed)
        case TutorialStep::AP_TUTORIAL:
            instruction = Tutorial::AP_TUTORIAL_INSTRUCTION;
            break;
        case TutorialStep::HE_TUTORIAL:
            instruction = Tutorial::HE_TUTORIAL_INSTRUCTION;
            break;
        case TutorialStep::SNIPER_TUTORIAL:
            instruction = Tutorial::SNIPER_TUTORIAL_INSTRUCTION;
            break;
        case TutorialStep::BULLET_TUTORIAL:
            instruction = Tutorial::BULLET_TUTORIAL_INSTRUCTION;
            break;
        case TutorialStep::RICOCHET_TUTORIAL:
            instruction = Tutorial::RICOCHET_TUTORIAL_INSTRUCTION;
            break;
        case TutorialStep::PENETRATION_TUTORIAL:
            instruction = Tutorial::PENETRATION_TUTORIAL_INSTRUCTION;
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
        case TutorialStep::DRIFT_TUTORIAL: {
            std::ostringstream stream;
            float held_seconds = state.drift_hold_time_ms / 1000.f;
            float required_seconds = Tutorial::DRIFT_HOLD_REQUIRED_MS / 1000.f;
            stream << Tutorial::DRIFT_PROGRESS_PREFIX << ": "
                   << std::fixed << std::setprecision(1)
                   << std::min(held_seconds, required_seconds)
                   << "/" << required_seconds << " s";
            progress_text = stream.str();
            break;
        }
        case TutorialStep::SWITCH_AMMO_TUTORIAL: {
            // Show counts for each ammo type
            progress_text = "Switch Ammo: AP (" + std::to_string(state.switch_ap_shots) + "/" + std::to_string(Tutorial::SWITCH_AMMO_REQUIRED_SHOTS) + ") ";
            progress_text += "HE (" + std::to_string(state.switch_he_shots) + "/" + std::to_string(Tutorial::SWITCH_AMMO_REQUIRED_SHOTS) + ") ";
            progress_text += "Bullet (" + std::to_string(state.switch_bullet_shots) + "/" + std::to_string(Tutorial::SWITCH_AMMO_REQUIRED_SHOTS) + ")";
            break;
        }
        case TutorialStep::AP_TUTORIAL:
            progress_text = std::string("AP Tutorial Progress: ") +
                          std::to_string(state.targets_destroyed) + "/" +
                          std::to_string(Tutorial::AP_CRUISERS_REQUIRED);
            break;
        case TutorialStep::HE_TUTORIAL:
            progress_text = "HE Tutorial: Penetrations (" + std::to_string(state.he_penetrations) + "/" + std::to_string(Tutorial::HE_PENETRATIONS_REQUIRED) + ") ";
            progress_text += "Splash (" + std::to_string(state.he_splashes) + "/" + std::to_string(Tutorial::HE_SPLASHES_REQUIRED) + ")";
            break;
        case TutorialStep::SNIPER_TUTORIAL:
            progress_text = std::string(Tutorial::SNIPER_PROGRESS_PREFIX) + ": " +
                          std::to_string(state.sniper_kills) + "/" +
                          std::to_string(Tutorial::SNIPER_KILLS_REQUIRED);
            break;
        case TutorialStep::BULLET_TUTORIAL:
            progress_text = std::string("Bullet Tutorial: Kills ") +
                          std::to_string(state.bullet_kills) + "/" +
                          std::to_string(Tutorial::BULLET_HELLDOGS_REQUIRED);
            break;
        case TutorialStep::RICOCHET_TUTORIAL:
            progress_text = std::string("Ricochet Tutorial: ") +
                          std::to_string(state.ricochets) + "/" +
                          std::to_string(Tutorial::RICOCHET_REQUIRED);
            break;
        case TutorialStep::PENETRATION_TUTORIAL:
            progress_text = std::string("Penetration Tutorial: ") +
                          std::to_string(state.heavy_armor_kills) + "/" +
                          std::to_string(Tutorial::HEAVY_ARMOR_KILLS_REQUIRED);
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

void TutorialSystem::updateDescriptionDisplay(TutorialStep step) {
    const char* description_text = "";

    switch (step) {
        case TutorialStep::SWITCH_AMMO_TUTORIAL:
            description_text = Tutorial::SWITCH_AMMO_DESCRIPTION;
            break;
        case TutorialStep::DRIFT_TUTORIAL:
            description_text = Tutorial::DRIFT_TUTORIAL_DESCRIPTION;
            break;
        case TutorialStep::AP_TUTORIAL:
            description_text = Tutorial::AP_TUTORIAL_DESCRIPTION;
            break;
        case TutorialStep::HE_TUTORIAL:
            description_text = Tutorial::HE_TUTORIAL_DESCRIPTION;
            break;
        case TutorialStep::SNIPER_TUTORIAL:
            description_text = Tutorial::SNIPER_TUTORIAL_DESCRIPTION;
            break;
        case TutorialStep::BULLET_TUTORIAL:
            description_text = Tutorial::BULLET_TUTORIAL_DESCRIPTION;
            break;
        case TutorialStep::RICOCHET_TUTORIAL:
            description_text = Tutorial::RICOCHET_TUTORIAL_DESCRIPTION;
            break;
        case TutorialStep::PENETRATION_TUTORIAL:
            description_text = Tutorial::PENETRATION_TUTORIAL_DESCRIPTION;
            break;
        default:
            // Remove description text entity if it exists
            if (registry.texts.has(description_text_entity)) {
                registry.remove_all_components_of(description_text_entity);
                description_text_entity = Entity();
            }
            return;
    }
    
    if (!registry.texts.has(description_text_entity)) {
        description_text_entity = Entity();
        Motion& motion = registry.motions.emplace(description_text_entity);
        motion.position = Tutorial::DESCRIPTION_TEXT_POS;
        motion.scale = {1.0f, 1.0f};

        Text& text = registry.texts.emplace(description_text_entity);
        text.content = description_text;
        text.color = Tutorial::DESCRIPTION_TEXT_COLOR;
        text.scale = Tutorial::DESCRIPTION_TEXT_SCALE;
        text.centered = true;

        RenderRequest& render_request = registry.renderRequests.emplace(description_text_entity);
        render_request.used_texture = TEXTURE_ASSET_ID::FONT_ATLAS;
        render_request.used_effect = EFFECT_ASSET_ID::TEXT;

        tutorial_entities.push_back(description_text_entity);
    } else {
        Text& text = registry.texts.get(description_text_entity);
        text.content = description_text;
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

    sniper_target_entity = Entity();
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

        // Mark generated tutorial target as tutorial entity to avoid it being pushed by physics
        registry.tutorialEntities.emplace(entity);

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

// ============================================
// Tutorial event hooks (invoked by other systems)
// ============================================

void TutorialSystem::onPlayerShot(ShellType shell_type) {
    if (!isActive() || !registry.tutorialStates.has(tutorial_state_entity)) {
        return;
    }

    TutorialState& state = registry.tutorialStates.get(tutorial_state_entity);
    if (state.current_step != TutorialStep::SWITCH_AMMO_TUTORIAL) {
        return;
    }

    switch (shell_type) {
        case ShellType::AP:
            state.switch_ap_shots++;
            break;
        case ShellType::HE:
            state.switch_he_shots++;
            break;
        case ShellType::Bullet:
            state.switch_bullet_shots++;
            break;
    }
}

void TutorialSystem::onRicochet() {
    if (!isActive() || !registry.tutorialStates.has(tutorial_state_entity)) {
        return;
    }

    TutorialState& state = registry.tutorialStates.get(tutorial_state_entity);
    if (state.current_step == TutorialStep::RICOCHET_TUTORIAL) {
        state.ricochets++;
    }
}

void TutorialSystem::onShellDamage(Entity target, const Shell& shell, bool penetrated, float damage) {
    if (!isActive() || damage <= 0.f) {
        return;
    }
    if (!registry.tutorialStates.has(tutorial_state_entity) || !registry.players.has(shell.owner)) {
        return;
    }

    TutorialState& state = registry.tutorialStates.get(tutorial_state_entity);
    if (state.current_step == TutorialStep::HE_TUTORIAL && shell.type == ShellType::HE) {
        if (penetrated) {
            state.he_penetrations++;
        } else {
            state.he_splashes++;
        }
    }

    if (state.current_step == TutorialStep::SNIPER_TUTORIAL && target == sniper_target_entity) {
        state.sniper_last_hit_was_sniper = shell.is_sniper_shot;
    }
}

bool TutorialSystem::shouldPreventEnemyDeath(Entity enemy, Survivable& survivable) {
    if (!isActive() || !registry.tutorialStates.has(tutorial_state_entity) || !registry.enemies.has(enemy)) {
        return false;
    }

    TutorialState& state = registry.tutorialStates.get(tutorial_state_entity);
    const Enemy& enemy_comp = registry.enemies.get(enemy);
    if (enemy_comp.type != EnemyType::CRUISER) {
        return false;
    }

    if (state.current_step == TutorialStep::HE_TUTORIAL) {
        bool objectives_met = (state.he_penetrations >= Tutorial::HE_PENETRATIONS_REQUIRED &&
                               state.he_splashes >= Tutorial::HE_SPLASHES_REQUIRED);
        if (!objectives_met && survivable.health <= 0) {
            survivable.health = 1;
            return true;
        }
    } else if (state.current_step == TutorialStep::RICOCHET_TUTORIAL) {
        bool objectives_met = (state.ricochets >= Tutorial::RICOCHET_REQUIRED);
        if (!objectives_met && survivable.health <= 0) {
            survivable.health = 1;
            return true;
        }
    } else if (state.current_step == TutorialStep::SNIPER_TUTORIAL && enemy == sniper_target_entity) {
        if (survivable.health <= 0) {
            if (!state.sniper_last_hit_was_sniper) {
                survivable.health = 1;
                return true;
            }
            state.sniper_last_hit_was_sniper = false;
        }
    }

    return false;
}

bool TutorialSystem::onEnemyKilled(Entity enemy) {
    if (!isActive() || !registry.tutorialStates.has(tutorial_state_entity) || !registry.enemies.has(enemy)) {
        return false;
    }

    TutorialState& state = registry.tutorialStates.get(tutorial_state_entity);
    const Enemy& enemy_comp = registry.enemies.get(enemy);

    switch (state.current_step) {
        case TutorialStep::AP_TUTORIAL:
            if (enemy_comp.type == EnemyType::CRUISER) {
                state.targets_destroyed++;
                return true;
            }
            break;
        case TutorialStep::SNIPER_TUTORIAL:
            if (enemy_comp.type == EnemyType::CRUISER) {
                state.sniper_kills++;
                sniper_target_entity = Entity();
                return true;
            }
            break;
        case TutorialStep::BULLET_TUTORIAL:
            if (enemy_comp.type == EnemyType::HELLDOG) {
                state.bullet_kills++;
                return true;
            }
            break;
        case TutorialStep::PENETRATION_TUTORIAL:
            if (enemy_comp.type == EnemyType::CRUISER) {
                state.heavy_armor_kills++;
                return true;
            }
            break;
        default:
            break;
    }

    return false;
}

void TutorialSystem::onTutorialTargetDestroyed(Entity target) {
    if (!isActive() || !registry.tutorialStates.has(tutorial_state_entity)) {
        return;
    }

    TutorialState& state = registry.tutorialStates.get(tutorial_state_entity);
    state.targets_destroyed++;
}

// ============================================
// Input handling
// ============================================

void TutorialSystem::handle_key_input(int key, int action, HUDSystem* hud_system) {
    if (!isActive() || action != GLFW_PRESS) {
        return;
    }

    // Get current tutorial step
    if (!registry.tutorialStates.has(tutorial_state_entity)) {
        return;
    }

    TutorialState& tutorial_state = registry.tutorialStates.get(tutorial_state_entity);
    
    // Disable input during step transition
    if (tutorial_state.in_step_transition) {
        return;
    }
    
    TutorialStep current_step = tutorial_state.current_step;

    // Only allow shell switching in SWITCH_AMMO_TUTORIAL or PENETRATION_TUTORIAL
    if (current_step != TutorialStep::SWITCH_AMMO_TUTORIAL && 
        current_step != TutorialStep::PENETRATION_TUTORIAL) {
        return;
    }

    Entity tutorial_player = player_entity;
    if (!registry.weapons.has(tutorial_player)) {
        return;
    }

    ShellType new_shell_type = ShellType::AP;
    bool shell_changed = false;

    if (key == GLFW_KEY_1) {
        // Always allow AP shells
        new_shell_type = ShellType::AP;
        Weapon ap_weapon = WeaponPrototypes::create_weapon(new_shell_type);
        registry.weapons.get(tutorial_player) = ap_weapon;
        printf("Switched to AP shells\n");
        shell_changed = true;
    }
    else if (key == GLFW_KEY_2) {
        // HE shells not allowed in PENETRATION_TUTORIAL
        if (current_step == TutorialStep::PENETRATION_TUTORIAL) {
            printf("HE shells not available in PENETRATION_TUTORIAL\n");
            shell_changed = false;
        } else {
            new_shell_type = ShellType::HE;
            Weapon he_weapon = WeaponPrototypes::create_weapon(new_shell_type);
            registry.weapons.get(tutorial_player) = he_weapon;
            printf("Switched to HE shells\n");
            shell_changed = true;
        }
    }
    else if (key == GLFW_KEY_3) {
        // Always allow Bullet shells
        new_shell_type = ShellType::Bullet;
        Weapon bullet_weapon = WeaponPrototypes::create_weapon(new_shell_type);
        registry.weapons.get(tutorial_player) = bullet_weapon;
        printf("Switched to Bullet shells\n");
        shell_changed = true;
    }

    if (shell_changed && hud_system != nullptr) {
        hud_system->update_shell_type_display(new_shell_type);
    }
}

void TutorialSystem::handle_scroll_input(double yoffset, HUDSystem* hud_system) {
    if (!isActive()) {
        return;
    }

    // Get current tutorial step
    if (!registry.tutorialStates.has(tutorial_state_entity)) {
        return;
    }

    TutorialState& tutorial_state = registry.tutorialStates.get(tutorial_state_entity);
    TutorialStep current_step = tutorial_state.current_step;

    // Only allow shell switching in SWITCH_AMMO_TUTORIAL or PENETRATION_TUTORIAL
    if (current_step != TutorialStep::SWITCH_AMMO_TUTORIAL && 
        current_step != TutorialStep::PENETRATION_TUTORIAL) {
        return;
    }

    Entity tutorial_player = player_entity;
    if (!registry.weapons.has(tutorial_player)) {
        return;
    }

    ShellType current_shell_type = registry.weapons.get(tutorial_player).shell_proto.type;
    ShellType new_shell_type = current_shell_type;

    if (current_step == TutorialStep::PENETRATION_TUTORIAL) {
        // In penetration tutorial: only AP and Bullet (skip HE)
        if (yoffset < 0) {
            // Scroll down: AP -> Bullet, Bullet -> AP
            new_shell_type = (current_shell_type == ShellType::AP) ? ShellType::Bullet : ShellType::AP;
        } else if (yoffset > 0) {
            // Scroll up: AP -> Bullet, Bullet -> AP
            new_shell_type = (current_shell_type == ShellType::AP) ? ShellType::Bullet : ShellType::AP;
        }
    } else {
        // SWITCH_AMMO_TUTORIAL: normal cycling through all three
        if (yoffset < 0) {
            // Scroll down: AP -> HE -> Bullet -> AP
            switch (current_shell_type) {
                case ShellType::AP:
                    new_shell_type = ShellType::HE;
                    break;
                case ShellType::HE:
                    new_shell_type = ShellType::Bullet;
                    break;
                case ShellType::Bullet:
                    new_shell_type = ShellType::AP;
                    break;
            }
        } else if (yoffset > 0) {
            // Scroll up: AP -> Bullet -> HE -> AP
            switch (current_shell_type) {
                case ShellType::AP:
                    new_shell_type = ShellType::Bullet;
                    break;
                case ShellType::HE:
                    new_shell_type = ShellType::AP;
                    break;
                case ShellType::Bullet:
                    new_shell_type = ShellType::HE;
                    break;
            }
        }
    }

    // Apply new shell type if changed
    if (new_shell_type != current_shell_type) {
        Weapon new_weapon = WeaponPrototypes::create_weapon(new_shell_type);
        registry.weapons.get(tutorial_player) = new_weapon;

        if (hud_system != nullptr) {
            hud_system->update_shell_type_display(new_shell_type);
        }

        const char* shell_name = "";
        switch (new_shell_type) {
            case ShellType::AP:
                shell_name = "AP";
                break;
            case ShellType::HE:
                shell_name = "HE";
                break;
            case ShellType::Bullet:
                shell_name = "Bullet";
                break;
        }
        printf("Switched to %s shells\n", shell_name);
    }


}

bool TutorialSystem::isSniperStepActive() const {
    if (!isActive()) {
        return false;
    }

    if (!registry.tutorialStates.has(tutorial_state_entity)) {
        return false;
    }

    const TutorialState& tutorial_state = registry.tutorialStates.get(tutorial_state_entity);
    return tutorial_state.current_step == TutorialStep::SNIPER_TUTORIAL && !tutorial_state.in_step_transition;
}
