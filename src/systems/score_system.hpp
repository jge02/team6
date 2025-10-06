#pragma once

#include <GLFW/glfw3.h>

// System responsible for score tracking and UI updates
class ScoreSystem {
public:
    ScoreSystem(GLFWwindow* window);
    
    // Mutators
    void add_points(unsigned int amount);
    void reset_score();

    // Accessors
    unsigned int get_score() const;
    
    void update_window_title();
    
private:
    GLFWwindow* window;
    unsigned int current_score;
};
