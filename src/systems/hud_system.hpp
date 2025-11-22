#pragma once

#include "common.hpp"
#include "components.hpp"
#include "tiny_ecs_registry.hpp"
#include <string>

class ScoreSystem;
class RenderSystem; 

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
    void initialize_hud(RenderSystem* renderer, Entity player, ScoreSystem* score_system);
     void initialize_icon(RenderSystem* renderer, Entity player, ScoreSystem* score_system);
    void update_shell_type_display(ShellType shell_type);

    // Toggle FPS display on/off
    void toggle_fps_display();

    void update_freeze_timer(float time_left_ms);
    void remove_freeze_timer();

    // Check if FPS display is currently shown
    bool is_fps_display_shown() const { return is_fps_shown; }

    // Clear all HUD elements (usually called on game restart)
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

    // === Damage Popups ===
    void process_popup_events();
    void update_popups(float elapsed_ms);

    // === Helper Methods ===
    Entity create_text(const std::string& content, vec2 position,
        float scale, vec3 color, bool centered);

    Entity create_sprite(RenderSystem* renderer, TEXTURE_ASSET_ID tex,
        vec2 position, vec2 size, float opacity = 1.0f);

    void select_shell_icon(Entity icon);

private:
    // === FPS Tracking ===
    bool  is_fps_shown;
    bool  fps_needs_update;
    float accumulated_fps_time;
    float current_fps;
    int   frame_count;
    Entity dumb_fps_display;
    Entity smart_fps_display;

    // === Player Health Tracking ===
    float  previous_player_health;
    float  previous_player_max_health;
    Entity dumb_player_health_display;
    Entity smart_player_health_display;

    // === Score Tracking ===
    unsigned int previous_points;
    Entity dumb_points_display;
    Entity smart_points_display;

    // === Shell Icons (picture) ===
    Entity shell_icon_ap;
    Entity shell_icon_he;
    Entity shell_icon_bullet;
  

    // === Enemy HP Labels ===
    float accumulated_enemy_hp_time;

    // === Damage Popups ===
    float damage_popup_rise_speed = -50.f;
    Entity popup;

    // === Drifting Text ===
    Entity drifting_text;
    float drifting_text_timer = 0.f;

    Entity freeze_timer_text;
};
