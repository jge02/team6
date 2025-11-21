#include "input_system.hpp"
#include <GLFW/glfw3.h>

InputSystem::InputSystem()
    : mouse_position(0.f, 0.f) {}

void InputSystem::handle_keyboard(int key, int action, int mod) {
    // Update key states
    if (action == GLFW_PRESS) {
        key_states[key] = true;
    } else if (action == GLFW_RELEASE) {
        key_states[key] = false;
    }
}

void InputSystem::handle_mouse_move(vec2 position) {
    mouse_position = position;
}

void InputSystem::handle_mouse_button(int button, int action, int mods) {
    // Update mouse button states
    if (action == GLFW_PRESS) {
        mouse_button_states[button] = true;
    } else if (action == GLFW_RELEASE) {
        mouse_button_states[button] = false;
    }
}

bool InputSystem::is_key_down(int key) const {
    auto it = key_states.find(key);
    return (it != key_states.end()) ? it->second : false;
}

bool InputSystem::is_mouse_button_held(int button) const {
    auto it = mouse_button_states.find(button);
    return (it != mouse_button_states.end()) ? it->second : false;
}

vec2 InputSystem::get_mouse_position() const {
    return mouse_position;
}

void InputSystem::clear_all_keys() {
    key_states.clear();
    mouse_button_states.clear();
}

InputSystem::KeyState InputSystem::get_movement_keys() const {
    KeyState state;
    state.up = is_key_down(GLFW_KEY_W) || is_key_down(GLFW_KEY_UP);
    state.down = is_key_down(GLFW_KEY_S) || is_key_down(GLFW_KEY_DOWN);
    state.left = is_key_down(GLFW_KEY_A) || is_key_down(GLFW_KEY_LEFT);
    state.right = is_key_down(GLFW_KEY_D) || is_key_down(GLFW_KEY_RIGHT);
    state.space = is_key_down(GLFW_KEY_SPACE);
    state.toggle_fps_display = is_key_down(GLFW_KEY_F);
    return state;
}
