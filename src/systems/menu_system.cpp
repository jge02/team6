#include "menu_system.hpp"
#include "render_system.hpp"
#include "score_system.hpp"
#include "world_system.hpp"
#include "world_init.hpp"
#include "tiny_ecs_registry.hpp"
#include <iostream>

MenuSystem::MenuSystem() : renderer(nullptr), score_system_ptr(nullptr), world_system_ptr(nullptr), menu_state_entity(Entity()) {
    mouse_position = {0, 0};
}

bool MenuSystem::init(RenderSystem* render_system) {
    renderer = render_system;
    
    // Create menu state entity
    menu_state_entity = Entity();
    MenuState& menu_state = registry.menuStates.emplace(menu_state_entity);
    menu_state.current_state = GameState::MAIN_MENU;
    
    // Create the main menu
    createMainMenu();
    
    return true;
}

void MenuSystem::step(float elapsed_ms) {
    if (!registry.menuStates.has(menu_state_entity)) return;
    
    MenuState& menu_state = registry.menuStates.get(menu_state_entity);
    
    // Update button hover states
    updateButtonHovers();
    
    // Handle any state-specific logic here
    // For now, we just keep the menu running
}

void MenuSystem::onKey(int key, int action, int mods) {
    if (!registry.menuStates.has(menu_state_entity)) return;
    
    MenuState& menu_state = registry.menuStates.get(menu_state_entity);
    
    // Handle escape key to go back or quit
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
        if (menu_state.current_state == GameState::MAIN_MENU) {
            handleButtonClick(MenuButton::QUIT_GAME);
        } else {
            handleButtonClick(MenuButton::BACK_TO_MENU);
        }
    }
    
    // Handle enter key to select highlighted button
    if (key == GLFW_KEY_ENTER && action == GLFW_PRESS) {
        // Find the currently highlighted button and activate it
        for (Entity entity : menu_entities) {
            if (registry.uiButtons.has(entity)) {
                const UIButton& button = registry.uiButtons.get(entity);
                if (button.is_hovered) {
                    handleButtonClick((MenuButton)button.button_id);
                    break;
                }
            }
        }
    }
}

void MenuSystem::onMouseMove(vec2 pos) {
    mouse_position = pos;
}

void MenuSystem::onMouseButton(int button, int action, int mods) {
    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) {
        // Check if we clicked on any button
        for (Entity entity : menu_entities) {
            if (registry.uiButtons.has(entity) && registry.motions.has(entity)) {
                const UIButton& ui_button = registry.uiButtons.get(entity);
                if (ui_button.is_hovered) {
                    handleButtonClick((MenuButton)ui_button.button_id);
                    break;
                }
            }
        }
    }
}

void MenuSystem::createMainMenu() {
    clearMenuEntities();
    
    // Create title
    Entity title = createText("SPACE DEFENDER", {window_width_px / 2.0f, 150.0f}, 2.0f, {1.0f, 1.0f, 1.0f}, true);
    menu_entities.push_back(title);
    
    // Create menu buttons
    float button_y = 300.0f;
    float button_spacing = 80.0f;
    
    Entity start_button = createButton("START GAME", {window_width_px / 2.0f, button_y}, MenuButton::START_GAME);
    menu_entities.push_back(start_button);
    
    Entity tutorial_button = createButton("TUTORIAL", {window_width_px / 2.0f, button_y + button_spacing}, MenuButton::TUTORIAL);
    menu_entities.push_back(tutorial_button);
    
    Entity score_button = createButton("BEST RECORD", {window_width_px / 2.0f, button_y + 2 * button_spacing}, MenuButton::SCORE_LIST);
    menu_entities.push_back(score_button);
    
    Entity quit_button = createButton("QUIT GAME", {window_width_px / 2.0f, button_y + 3 * button_spacing}, MenuButton::QUIT_GAME);
    menu_entities.push_back(quit_button);
    
    createBackground();
}

void MenuSystem::createGameOverMenu(unsigned int score)
{
	clearMenuEntities();

	// Create title
	Entity title = createText("GAME OVER", { window_width_px / 2.0f, 350.0f }, 2.0f, { 1.0f, 1.0f, 1.0f }, true);
	menu_entities.push_back(title);
	Entity scoreText = createText("SCORE:" + std::to_string(score), { window_width_px / 2.0f, 400.0f },
		1.0f, { 1.0f, 1.0f, 1.0f }, true);
	menu_entities.push_back(scoreText);

	// Create menu buttons
	float button_y = 500.0f;

	Entity restart_button = createButton("RESTART GAME", { window_width_px / 2, button_y }
	, MenuButton::START_GAME);
	menu_entities.push_back(restart_button);

	Entity mainMenu_button = createButton("BACK TO MAIN MENU", { window_width_px / 2, button_y+80 }
	, MenuButton::BACK_TO_MENU);
	menu_entities.push_back(mainMenu_button);

	createBackground();
}

void MenuSystem::createTutorial() {
    clearMenuEntities();

    // Create tutorial title
    Entity title = createText("INTERACTIVE TUTORIAL", {window_width_px / 2.0f, 100.0f}, 2.0f, {1.0f, 1.0f, 0.0f}, true);
    menu_entities.push_back(title);

    // Create tutorial description
    std::vector<std::string> tutorial_lines = {
        "Learn how to play Space Defender!",
        "",
        "This interactive tutorial will teach you:",
        "- Movement controls (WASD)",
        "- Aiming with mouse",
        "- Shooting mechanics",
        "- Dodging enemy fire",
        "- Combat strategies",
        "",
        "Click START to begin the interactive tutorial"
    };

    float text_y = 180.0f;
    float line_spacing = 40.0f;

    for (const std::string& line : tutorial_lines) {
        if (line.empty()) {
            text_y += line_spacing * 0.5f;
            continue;
        }
        float scale = (line.find("Click START") != std::string::npos) ? 1.2f : 1.0f;
        vec3 color = (line.find("-") != std::string::npos) ? vec3{0.8f, 0.8f, 1.0f} : vec3{1.0f, 1.0f, 1.0f};
        Entity text = createText(line, {window_width_px / 2.0f, text_y}, scale, color, true);
        menu_entities.push_back(text);
        text_y += line_spacing;
    }

    // Start tutorial button
    Entity start_button = createButton("START", {window_width_px / 2.0f, text_y + 60.0f}, MenuButton::START_TUTORIAL);
    menu_entities.push_back(start_button);

    // Back button
    Entity back_button = createButton("BACK TO MENU", {window_width_px / 2.0f, text_y + 120.0f}, MenuButton::BACK_TO_MENU);
    menu_entities.push_back(back_button);

    createBackground();
}

void MenuSystem::createScoreList() {
    clearMenuEntities();
    
    // Create high score title  
    Entity title = createText("HIGH SCORE RECORD", {window_width_px / 2.0f, 100.0f}, 2.5f, {1.0f, 0.84f, 0.0f}, true);
    menu_entities.push_back(title);
    
    // Get the high score
    unsigned int high_score = 0;
    if (score_system_ptr != nullptr) {
        high_score = score_system_ptr->get_high_score();
    }
    
    float score_y = 220.0f;
    
    // Display the high score with trophy emoji effect
    Entity trophy = createText("🏆", {window_width_px / 2.0f, score_y}, 3.0f, {1.0f, 0.84f, 0.0f}, true);
    menu_entities.push_back(trophy);
    score_y += 100.0f;
    
    std::string score_text = "HIGHEST SCORE: " + std::to_string(high_score);
    Entity score_entity = createText(score_text, {window_width_px / 2.0f, score_y}, 2.0f, {0.3f, 1.0f, 0.3f}, true);
    menu_entities.push_back(score_entity);
    score_y += 80.0f;
    
    //励志文本
    if (high_score == 0) {
        Entity encouragement = createText("No high score yet! Start playing to set a record!", 
                                         {window_width_px / 2.0f, score_y}, 1.0f, {0.8f, 0.8f, 0.8f}, true);
        menu_entities.push_back(encouragement);
    } else if (high_score < 100) {
        Entity encouragement = createText("Good start! Keep practicing to improve your score!", 
                                         {window_width_px / 2.0f, score_y}, 1.0f, {0.8f, 0.8f, 0.8f}, true);
        menu_entities.push_back(encouragement);
    } else if (high_score < 200) {
        Entity encouragement = createText("Nice! You're getting better! Aim higher!", 
                                         {window_width_px / 2.0f, score_y}, 1.0f, {0.8f, 0.8f, 0.8f}, true);
        menu_entities.push_back(encouragement);
    } else {
        Entity encouragement = createText("Impressive! You are a Space Defender Master!", 
                                         {window_width_px / 2.0f, score_y}, 1.0f, {1.0f, 0.84f, 0.0f}, true);
        menu_entities.push_back(encouragement);
    }
    score_y += 60.0f;
    
    // Back button
    Entity back_button = createButton("BACK TO MENU", {window_width_px / 2.0f, score_y + 60.0f}, MenuButton::BACK_TO_MENU);
    menu_entities.push_back(back_button);
    
    createBackground();
}

void MenuSystem::switchToState(GameState new_state) {
    if (!registry.menuStates.has(menu_state_entity)) return;
    
    MenuState& menu_state = registry.menuStates.get(menu_state_entity);
    menu_state.previous_state = menu_state.current_state;
    menu_state.current_state = new_state;
    
    // Reset global tinting when leaving flashy menu states so tutorial/info screens look normal
    if (!registry.screenStates.components.empty() &&
        new_state != GameState::MAIN_MENU &&
        new_state != GameState::PAUSED) {
        ScreenState& screen_state = registry.screenStates.components[0];
        screen_state.color_tint = { 1.f, 1.f, 1.f };
        screen_state.darken_screen_factor = 0.f;
    }
    
    // Create appropriate UI for new state
    switch (new_state) {
        case GameState::MAIN_MENU:
            createMainMenu();
            // Restore window title
            if (score_system_ptr != nullptr) {
                score_system_ptr->reset_window_title();
            }
            break;
        case GameState::TUTORIAL:
            createTutorial();
            break;
        case GameState::SCORE_LIST:
            createScoreList();
            break;
        case GameState::IN_GAME:
            clearMenuEntities(); // Clear menu when entering game
            break;
        case GameState::TUTORIAL_IN_PROGRESS:
            clearMenuEntities(); // Clear menu when entering tutorial
            break;
        default:
            break;
    }
}

GameState MenuSystem::getCurrentState() const {
    if (!registry.menuStates.has(menu_state_entity)) return GameState::MAIN_MENU;
    return registry.menuStates.get(menu_state_entity).current_state;
}

void MenuSystem::clearMenuEntities() {
    for (Entity entity : menu_entities) {
        registry.remove_all_components_of(entity);
    }
    menu_entities.clear();
}

Entity MenuSystem::createText(const std::string& content, vec2 position, float scale, vec3 color, bool centered) {
    Entity text_entity = Entity();
    
    // Add motion component
    Motion& motion = registry.motions.emplace(text_entity);
    motion.position = position;
    motion.scale = {scale, scale};
    
    // Add text component
    Text& text = registry.texts.emplace(text_entity);
    text.content = content;
    text.color = color;
    text.scale = scale;
    text.centered = centered;
    
    // Add render request
    RenderRequest& render_request = registry.renderRequests.emplace(text_entity);
    render_request.used_texture = TEXTURE_ASSET_ID::FONT_ATLAS;
    render_request.used_effect = EFFECT_ASSET_ID::TEXT;
    render_request.used_geometry = GEOMETRY_BUFFER_ID::TEXT_QUAD;
    
    // Add render layer to ensure text renders on top of background
    RenderLayer& layer = registry.renderLayers.emplace(text_entity);
    layer.layer = LAYER_HUD;  // Render text at HUD level (100)
    
    return text_entity;
}

Entity MenuSystem::createButton(const std::string& text, vec2 position, MenuButton button_id) {
    Entity button_entity = Entity();
    
    // Add motion component
    Motion& motion = registry.motions.emplace(button_entity);
    motion.position = position;
    motion.scale = {1.2f, 1.2f};
    
    // Add text component
    Text& text_comp = registry.texts.emplace(button_entity);
    text_comp.content = text;
    text_comp.color = {0.8f, 0.8f, 0.8f};
    text_comp.scale = 1.2f;
    text_comp.centered = true;
    
    // Add UI button component
    UIButton& button = registry.uiButtons.emplace(button_entity);
    button.text = text;
    button.button_id = (int)button_id;
    button.normal_color = {0.8f, 0.8f, 0.8f};
    button.hover_color = {1.0f, 1.0f, 0.0f};
    button.current_color = button.normal_color;
    
    // Add render request
    RenderRequest& render_request = registry.renderRequests.emplace(button_entity);
    render_request.used_texture = TEXTURE_ASSET_ID::FONT_ATLAS;
    render_request.used_effect = EFFECT_ASSET_ID::TEXT;
    render_request.used_geometry = GEOMETRY_BUFFER_ID::TEXT_QUAD;
    
    // Add render layer to ensure button renders on top of background
    RenderLayer& layer = registry.renderLayers.emplace(button_entity);
    layer.layer = LAYER_HUD;  // Render buttons at HUD level (100)
    
    return button_entity;
}

void MenuSystem::updateButtonHovers() {
    for (Entity entity : menu_entities) {
        if (registry.uiButtons.has(entity) && registry.motions.has(entity) && registry.texts.has(entity)) {
            UIButton& button = registry.uiButtons.get(entity);
            Text& text = registry.texts.get(entity);
            const Motion& motion = registry.motions.get(entity);
            
            // Simple bounding box check (this is simplified)
            float button_width = 200.0f; // Approximate button width
            float button_height = 40.0f;  // Approximate button height
            
            bool was_hovered = button.is_hovered;
            button.is_hovered = (mouse_position.x >= motion.position.x - button_width/2 &&
                               mouse_position.x <= motion.position.x + button_width/2 &&
                               mouse_position.y >= motion.position.y - button_height/2 &&
                               mouse_position.y <= motion.position.y + button_height/2);
            
            // Update color based on hover state
            if (button.is_hovered) {
                text.color = button.hover_color;
            } else {
                text.color = button.normal_color;
            }
        }
    }
}

void MenuSystem::handleButtonClick(MenuButton button_id) {
    switch (button_id) {
        case MenuButton::START_GAME:
            switchToState(GameState::IN_GAME);
            // Need to trigger the actual game initialization
            // This will be handled in the world system by checking state changes
            break;
        case MenuButton::TUTORIAL:
            switchToState(GameState::TUTORIAL);
            break;
        case MenuButton::START_TUTORIAL:
            // Start interactive tutorial mode
            switchToState(GameState::TUTORIAL_IN_PROGRESS);
            break;
        case MenuButton::SCORE_LIST:
            switchToState(GameState::SCORE_LIST);
            break;
        case MenuButton::QUIT_GAME:
            // Request clean exit through world system to ensure proper resource cleanup
            std::cout << "Quit game requested" << std::endl;
            if (world_system_ptr) {
                world_system_ptr->request_quit();
            }
            break;
        case MenuButton::BACK_TO_MENU:
            switchToState(GameState::MAIN_MENU);
            break;
    }
}

void MenuSystem::createBackground() {
    std::cout << "[MenuSystem] Creating bright starfield menu background..." << std::endl;
    
    // Bright static starfield with water effect
    Entity bg1 = ::createBackground(renderer,
                                    {window_width_px / 2.0f, window_height_px / 2.0f},
                                    TEXTURE_ASSET_ID::DARKSTARTS,
                                    0.f);  // Static
    RenderLayer& layer1 = registry.renderLayers.get(bg1);
    layer1.layer = LAYER_BACKGROUND - 50;
    registry.colors.insert(bg1, {1.0f, 1.0f, 1.0f});  // BRIGHT WHITE - stars visible!
    menu_entities.push_back(bg1);
    
    std::cout << "[MenuSystem] Bright menu background created!" << std::endl;
}
