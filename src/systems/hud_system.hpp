#pragma once

#include "common.hpp"
#include "components.hpp"
#include "tiny_ecs_registry.hpp"
#include <string>

class ScoreSystem;

// Manages all Heads-Up Display elements
class HUDSystem {
public:
    HUDSystem();
    ~HUDSystem();

    /**
     * Update all HUD elements
     * @param elapsed_ms Time elapsed since last update
     * @param player Current player entity
     * @param score_system Pointer to score system for score display updates
     */
    void update(float elapsed_ms, Entity player, ScoreSystem* score_system);

    /**
     * Initialize HUD elements at game start/restart
     * @param player Player entity to track
     * @param score_system Pointer to score system for score display initialization
     */
    void initialize_hud(Entity player, ScoreSystem* score_system);

    void highlight_AP();

    void highlight_HE();

    void highlight_bullet();

    /**
     * Update shell type display
     * @param shell_type Current shell type
     */
    void update_shell_type_display(ShellType shell_type);

    /**
     * Toggle FPS display on/off
     */
    void toggle_fps_display();

    /**
     * Check if FPS display is currently shown
     */
    bool is_fps_display_shown() const { return is_fps_shown; }

    /**
     * Clear all HUD elements (usually called on game restart)
     */
    void clear_all();

private:
    // === FPS Display ===
    void update_fps_counter(float elapsed_ms);
    
    // === Player Health Display ===
    void update_player_health_display(Entity player);
    
    // === Score Display ===
    void update_score_display(unsigned int score);
    
    // === Enemy HP Labels ===
    void update_enemy_hp_labels(float elapsed_ms);
    void cleanup_invalid_enemy_labels();
    void update_or_create_enemy_labels();
    
    // === Helper Methods ===
    Entity create_text(const std::string& content, vec2 position, 
                      float scale, vec3 color, bool centered);

    // === FPS Tracking ===
    bool is_fps_shown;
    bool fps_needs_update;
    float accumulated_fps_time;
    float current_fps;
    int frame_count;
    Entity dumb_fps_display;
	Entity smart_fps_display;

    // === Player Health Tracking ===
    float previous_player_health;
    float previous_player_max_health;
    Entity dumb_player_health_display;
	Entity smart_player_health_display;

    // === Score Tracking ===
    unsigned int previous_points;
    Entity dumb_points_display;
	Entity smart_points_display;

    // === Shell Type Display ===
    Entity dumb_shell_type_display;
	Entity smart_shell_type_display_AP;
    Entity smart_shell_type_display_HE;
    Entity smart_shell_type_display_bullet;

    // === Enemy HP Labels ===
    float accumulated_enemy_hp_time;
};
