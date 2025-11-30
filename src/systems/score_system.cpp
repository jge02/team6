#include "score_system.hpp"
#include "../ext/project_path.hpp"
#include "../game_config.hpp"
#include <sstream>
#include <fstream>
#include <iostream>

ScoreSystem::ScoreSystem(GLFWwindow* window)
    : window(window), current_score(0), high_score(0), new_high_score_achieved(false) {
    // Set high score file path in user's home directory
    high_score_file = std::string(PROJECT_SOURCE_DIR) + "data" + "/high_score.txt";
    
    load_high_score();
}

void ScoreSystem::add_points(unsigned int amount) {
    current_score += amount;
    
    // Instantly check and update high score
    if (current_score > high_score) {
        high_score = current_score;
        new_high_score_achieved = true;
        save_high_score();
    }
    
    update_window_title();
}

void ScoreSystem::reset_score() {
    current_score = 0;
    new_high_score_achieved = false;
    update_window_title();
}

unsigned int ScoreSystem::get_score() const {
    return current_score;
}

void ScoreSystem::update_window_title() {
    std::stringstream title_ss;
    title_ss << "Points: " << current_score << " | High Score: " << high_score;
    if (new_high_score_achieved) {
        title_ss << " [NEW RECORD!]";
    }
    glfwSetWindowTitle(window, title_ss.str().c_str());
}

unsigned int ScoreSystem::get_high_score() const {
    return high_score;
}

bool ScoreSystem::is_new_high_score() const {
    return new_high_score_achieved;
}

void ScoreSystem::check_and_update_high_score() {
    if (current_score > high_score) {
        high_score = current_score;
        new_high_score_achieved = true;
        save_high_score();
        std::cout << "🎉 New high score: " << high_score << "!" << std::endl;
    }
}

void ScoreSystem::load_high_score() {
    std::ifstream file(high_score_file);
    if (file.is_open()) {
        file >> high_score;
        file.close();
        std::cout << "Loaded high score: " << high_score << std::endl;
    } else {
        high_score = 0;
        std::cout << "No previous high score found, starting fresh!" << std::endl;
    }
}

void ScoreSystem::save_high_score() {
    std::ofstream file(high_score_file);
    if (file.is_open()) {
        file << high_score;
        file.close();
        std::cout << "High score saved: " << high_score << std::endl;
    } else {
        std::cerr << "Failed to save high score!" << std::endl;
    }
}

void ScoreSystem::reset_window_title() {
    glfwSetWindowTitle(window, GameConfig::WINDOW_TITLE);
}
