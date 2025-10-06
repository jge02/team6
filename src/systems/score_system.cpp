#include "score_system.hpp"
#include <sstream>

ScoreSystem::ScoreSystem(GLFWwindow* window)
    : window(window), current_score(0) {
}

void ScoreSystem::add_points(unsigned int amount) {
    current_score += amount;
    update_window_title();
}

void ScoreSystem::reset_score() {
    current_score = 0;
    update_window_title();
}

unsigned int ScoreSystem::get_score() const {
    return current_score;
}

void ScoreSystem::update_window_title() {
    std::stringstream title_ss;
    title_ss << "Points: " << current_score;
    glfwSetWindowTitle(window, title_ss.str().c_str());
}
