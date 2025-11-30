#pragma once

#include <GLFW/glfw3.h>
#include <string>

// System responsible for score tracking and UI updates
class ScoreSystem {
public:
    ScoreSystem(GLFWwindow* window);
    
    // Mutators
    void add_points(unsigned int amount);
    void reset_score();

    // Accessors
    unsigned int get_score() const;
    unsigned int get_high_score() const;
    bool is_new_high_score() const;
    
    // High score management
    void check_and_update_high_score();
    void load_high_score();
    void save_high_score();
    
    void update_window_title();
    void reset_window_title();
    
private:
    GLFWwindow* window;
    unsigned int current_score;
    unsigned int high_score;
    bool new_high_score_achieved;
    std::string high_score_file;
};
