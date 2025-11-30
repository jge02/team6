#pragma once

#include "common.hpp"
#include "components.hpp"
#include "tiny_ecs.hpp"

// Forward declarations
class RenderSystem;
class WorldSystem;

// System responsible for managing menu states and UI interactions
class MenuSystem {
public:
    MenuSystem();
    
    // Initialize the menu system
    bool init(RenderSystem* renderer);
    
    // Set the world system for quit handling
    void set_world_system(WorldSystem* world_system) { this->world_system_ptr = world_system; }
    
    // Update menu state and handle interactions
    void step(float elapsed_ms);
    
    // Handle keyboard input for menu navigation
    void onKey(int key, int action, int mods);
    
    // Handle mouse input for menu interactions
    void onMouseMove(vec2 pos);
    void onMouseButton(int button, int action, int mods);
    
    // Create the main menu UI
    void createMainMenu();

    
    // Create game over menu
    void createGameOverMenu(unsigned int score);
    
    // Create tutorial screen
    void createTutorial();
    
    // Create score ranking screen  
    void createScoreList();
    void set_score_system(class ScoreSystem* score_system) { this->score_system_ptr = score_system; }
    
    // Switch between different game states
    void switchToState(GameState new_state);
    
    // Get current game state
    GameState getCurrentState() const;
    
    // Clean up menu entities
    void clearMenuEntities();
    
private:
    RenderSystem* renderer;
    class ScoreSystem* score_system_ptr;
    WorldSystem* world_system_ptr;
    Entity menu_state_entity;
    std::vector<Entity> menu_entities;
    vec2 mouse_position;
    
    // Menu button IDs
    enum class MenuButton {
        START_GAME = 0,
        TUTORIAL = 1,
        SCORE_LIST = 2,
        QUIT_GAME = 3,
        BACK_TO_MENU = 4,
        START_TUTORIAL = 5
    };
    
    // Create a text entity
    Entity createText(const std::string& content, vec2 position, float scale, vec3 color, bool centered = true);
    
    // Create a button entity
    Entity createButton(const std::string& text, vec2 position, MenuButton button_id);
    
    // Update button hover states based on mouse position
    void updateButtonHovers();
    
    // Handle button clicks
    void handleButtonClick(MenuButton button_id);
    
    // Create background elements
    void createBackground();
};
