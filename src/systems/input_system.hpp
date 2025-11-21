#pragma once

#include "common.hpp"
#include <map>

// System responsible for handling all user input.
class InputSystem {
public:
    InputSystem();
    
    // Input event handlers
    void handle_keyboard(int key, int action, int mod);
    void handle_mouse_move(vec2 position);
    void handle_mouse_button(int button, int action, int mods);
    
    // Query methods
    bool is_key_down(int key) const;
    bool is_mouse_button_held(int button) const;
    vec2 get_mouse_position() const;
    
    // Clear all input states
    void clear_all_keys();
    
    // Key state structure
    struct KeyState {
        bool up = false;
        bool down = false;
        bool left = false;
        bool right = false;
        bool space = false;
        bool toggle_fps_display = false;
    };
    KeyState get_movement_keys() const;
    
private:
    std::map<int, bool> key_states;
    std::map<int, bool> mouse_button_states;
    vec2 mouse_position;
};
