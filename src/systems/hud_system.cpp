#include "hud_system.hpp"
#include "game_config.hpp"
#include "score_system.hpp"
#include <string>
#include <unordered_map>

using namespace GameConfig;

HUDSystem::HUDSystem()
    : is_fps_shown(false)
    , fps_needs_update(false)
    , accumulated_fps_time(0.f)
    , current_fps(0.f)
    , frame_count(0)
    , dumb_fps_display(Entity())
	, smart_fps_display(Entity())
    , previous_player_health(0.f)
    , previous_player_max_health(0.f)
    , dumb_player_health_display(Entity())
	, smart_player_health_display(Entity())
    , previous_points(0)
    , dumb_points_display(Entity())
	, smart_points_display(Entity())
    , dumb_shell_type_display(Entity())
    , smart_shell_type_display_AP(Entity())
    , smart_shell_type_display_HE(Entity())
    , smart_shell_type_display_bullet(Entity())
    , accumulated_enemy_hp_time(0.f)
{
}

HUDSystem::~HUDSystem() {
    clear_all();
}

void HUDSystem::update(float elapsed_ms, Entity player, ScoreSystem* score_system) {
    // Update FPS counter
    update_fps_counter(elapsed_ms);

    // Update player health display
    update_player_health_display(player);

    // Update score display
    if (score_system) {
        update_score_display(score_system->get_score());
    }

    // Update enemy HP labels
    update_enemy_hp_labels(elapsed_ms);
}

void HUDSystem::initialize_hud(Entity player, ScoreSystem* score_system) {
    // Clear any existing HUD elements
    clear_all();

    // Initialize FPS display if enabled
    if (is_fps_shown) {
        dumb_fps_display = create_text(DUMB_FPS_LABEL_PREFIX,
                                 DUMB_FPS_LABEL_POS, DUMB_FPS_LABEL_SIZE, DUMB_FPS_LABEL_COLOR, true);

        smart_fps_display = create_text(std::to_string((int)current_fps),
			DUMB_FPS_LABEL_POS + SMART_FPS_LABEL_OFFSET, SMART_FPS_LABEL_SIZE, SMART_FPS_LABEL_COLOR, true);
    }

    // Initialize shell type display
    dumb_shell_type_display = create_text(DUMB_SHELL_TYPE_DISPLAY,
                                    DUMB_SHELL_TYPE_LABEL_POS, DUMB_SHELL_TYPE_LABEL_SIZE, 
                                    DUMB_SHELL_TYPE_LABEL_COLOR, true);

    highlight_AP();

    // Initialize score display
    previous_points = 0;
    dumb_points_display = create_text(DUMB_POINTS_LABEL_PREFIX,
                                DUMB_POINTS_LABEL_POS, DUMB_POINTS_LABEL_SIZE, DUMB_POINTS_LABEL_COLOR, true);

    smart_points_display = create_text("0",
		DUMB_POINTS_LABEL_POS + SMART_POINTS_LABEL_OFFSET, SMART_POINTS_LABEL_SIZE, SMART_POINTS_LABEL_COLOR, true);

    // Initialize player health display
    if (registry.survivables.has(player)) {
        const Survivable& survivable = registry.survivables.get(player);
        previous_player_health = survivable.health;
        previous_player_max_health = survivable.max_health;
        
        dumb_player_health_display = create_text(
            DUMB_PLAYER_HP_LABEL_PREFIX, DUMB_PLAYER_HP_LABEL_POS, DUMB_PLAYER_HP_LABEL_SIZE, DUMB_PLAYER_HP_LABEL_COLOR, true);

        smart_player_health_display = create_text(std::to_string((int)survivable.health) + "/" +
            std::to_string((int)survivable.max_health), DUMB_PLAYER_HP_LABEL_POS + SMART_PLAYER_HP_LABEL_OFFSET, SMART_PLAYER_HP_LABEL_SIZE, SMART_PLAYER_HP_LABEL_COLOR, true);
    }
}

void HUDSystem::update_shell_type_display(ShellType shell_type) {
    registry.remove_all_components_of(smart_shell_type_display_AP);
    registry.remove_all_components_of(smart_shell_type_display_HE);
    registry.remove_all_components_of(smart_shell_type_display_bullet);

    switch (shell_type) {
        case ShellType::AP:
            highlight_AP();
            break;
        case ShellType::HE:
            highlight_HE();
            break;
        case ShellType::Bullet:
            highlight_bullet();
            break;
        default:
			// Unreachable
            break;
    }
    
    //smart_shell_type_display_AP = 
}

void HUDSystem::toggle_fps_display() {
    is_fps_shown = !is_fps_shown;
    
    if (!is_fps_shown) {
        registry.remove_all_components_of(dumb_fps_display);
		registry.remove_all_components_of(smart_fps_display);
        dumb_fps_display = Entity();
		smart_fps_display = Entity();
    } else {
        fps_needs_update = true;
    }
}

// Clear all HUD elements
void HUDSystem::clear_all() {
    registry.remove_all_components_of(dumb_fps_display);
	registry.remove_all_components_of(smart_fps_display);
    registry.remove_all_components_of(dumb_player_health_display);
	registry.remove_all_components_of(smart_player_health_display);
    registry.remove_all_components_of(dumb_points_display);
	registry.remove_all_components_of(smart_points_display);
    registry.remove_all_components_of(dumb_shell_type_display);
    registry.remove_all_components_of(smart_shell_type_display_AP);
    registry.remove_all_components_of(smart_shell_type_display_HE);
    registry.remove_all_components_of(smart_shell_type_display_bullet);
    
    dumb_fps_display = Entity();
	smart_fps_display = Entity();
    dumb_player_health_display = Entity();
    dumb_points_display = Entity();
	smart_fps_display = Entity();
    dumb_shell_type_display = Entity();
    smart_shell_type_display_AP = Entity();
    smart_shell_type_display_HE = Entity();
    smart_shell_type_display_bullet = Entity();
}

// ========== Private Helpers ==========

void HUDSystem::update_fps_counter(float elapsed_ms) {
    accumulated_fps_time += elapsed_ms;
    frame_count++;
    
    // Update FPS calculation at fixed intervals
    if (accumulated_fps_time >= FPS_UPDATE_INTERVAL_MS) {
        current_fps = static_cast<float>(frame_count) / (accumulated_fps_time / 1000.f);
        accumulated_fps_time = 0.f;
        frame_count = 0;
        fps_needs_update = true;
    }
    
    // Update FPS display if shown and needs update
    if (is_fps_shown && fps_needs_update) {
		registry.remove_all_components_of(dumb_fps_display);
        registry.remove_all_components_of(smart_fps_display);
        dumb_fps_display = create_text(DUMB_FPS_LABEL_PREFIX,
			DUMB_FPS_LABEL_POS, DUMB_FPS_LABEL_SIZE, DUMB_FPS_LABEL_COLOR, true);

        smart_fps_display = create_text(std::to_string((int)current_fps),
            DUMB_FPS_LABEL_POS + SMART_FPS_LABEL_OFFSET, SMART_FPS_LABEL_SIZE, SMART_FPS_LABEL_COLOR, true);
        fps_needs_update = false;
    }
}

void HUDSystem::update_player_health_display(Entity player) {
    if (!registry.survivables.has(player)) {
        return;
    }
    
    const Survivable& survivable = registry.survivables.get(player);
    
    // Only update if health or max health changed
    if (survivable.health == previous_player_health && 
        survivable.max_health == previous_player_max_health) {
        return;
    }
    
    registry.remove_all_components_of(smart_player_health_display);
    
    // Display health (clamp to 0 minimum)
    int display_health = static_cast<int>(std::max(0.f, survivable.health));
    int display_max_health = static_cast<int>(survivable.max_health);
    
    smart_player_health_display = create_text(std::to_string(display_health) + "/" +
        std::to_string(display_max_health), DUMB_PLAYER_HP_LABEL_POS + SMART_PLAYER_HP_LABEL_OFFSET, SMART_PLAYER_HP_LABEL_SIZE, SMART_PLAYER_HP_LABEL_COLOR, true);
    
    previous_player_health = survivable.health;
    previous_player_max_health = survivable.max_health;
}

void HUDSystem::update_score_display(unsigned int score) {
    if (score == previous_points) {
        return;
    }
    
	registry.remove_all_components_of(smart_points_display);

    smart_points_display = create_text(std::to_string(score),
        DUMB_POINTS_LABEL_POS + SMART_POINTS_LABEL_OFFSET, SMART_POINTS_LABEL_SIZE, SMART_POINTS_LABEL_COLOR, true);
    previous_points = score;
}

void HUDSystem::update_enemy_hp_labels(float elapsed_ms) {
    accumulated_enemy_hp_time += elapsed_ms;
    
    // Update at fixed intervals
    if (accumulated_enemy_hp_time >= ENEMY_HP_LABEL_UPDATE_INTERVAL_MS) {
        cleanup_invalid_enemy_labels();
        update_or_create_enemy_labels();
        accumulated_enemy_hp_time = 0.f;
    }
}

// Remove labels for dead or invalid enemies
void HUDSystem::cleanup_invalid_enemy_labels() {
    for (int i = static_cast<int>(registry.enemyHPLabels.size()) - 1; i >= 0; --i) {
        Entity label_entity = registry.enemyHPLabels.entities[i];
        const EnemyHPLabel& hp_label = registry.enemyHPLabels.components[i];
        Entity enemy = hp_label.enemy;
        
        // Remove label if enemy is dead or doesn't have essential components
        if (!registry.motions.has(enemy) || !registry.survivables.has(enemy)) {
            registry.remove_all_components_of(label_entity);
        }
    }
}

// Update or create labels for all valid enemies
void HUDSystem::update_or_create_enemy_labels() {
    // Map of existing labels: Enemy Entity ID -> Label Entity
    std::unordered_map<unsigned int, Entity> enemy_to_label;
    for (size_t i = 0; i < registry.enemyHPLabels.size(); ++i) {
        Entity label_entity = registry.enemyHPLabels.entities[i];
        const EnemyHPLabel& hp_label = registry.enemyHPLabels.components[i];
        enemy_to_label[static_cast<unsigned int>(hp_label.enemy)] = label_entity;
    }
    
    // Update or create labels for all valid enemies
    for (Entity enemy : registry.deadlys.entities) {
        if (!registry.motions.has(enemy) || !registry.survivables.has(enemy)) {
            continue;
        }
        
        const Survivable& survivable = registry.survivables.get(enemy);
        std::string hp_text = std::to_string(static_cast<int>(survivable.health)) + 
                             "/" + std::to_string(static_cast<int>(survivable.max_health));
        
        auto it = enemy_to_label.find(static_cast<unsigned int>(enemy));
        if (it != enemy_to_label.end()) {
            // Update existing HP label
            Entity label = it->second;
            Text& text = registry.texts.get(label);
            if (text.content != hp_text) {
                text.content = hp_text;
            }
            
            // Remove flicker effect if present
            if (registry.flickerOpacities.has(label)) {
                registry.flickerOpacities.remove(label);
            }
        } else {
            // Create new HP label
            const Motion& motion = registry.motions.get(enemy);
            Entity label = create_text(
                hp_text,
                motion.position + ENEMY_HP_LABEL_OFFSET,
                ENEMY_HP_LABEL_SIZE,
                ENEMY_HP_LABEL_COLOR,
                true
            );
            
            // Mark owner
            EnemyHPLabel& hp_label = registry.enemyHPLabels.emplace(label);
            hp_label.enemy = enemy;
            
            // Attach to enemy
            Attach& attach = registry.attaches.emplace(label);
            attach.parent = enemy;
            attach.local_offset = ENEMY_HP_LABEL_OFFSET;
            attach.on_parent_missing = Attach::OnParentMissing::DestroyWithParent;
            attach.inherit_position = true;
            attach.inherit_angle = false;
        }
    }
}

// TODO: Use the arrow image to replace "<=" for the following 3 functions
inline void HUDSystem::highlight_AP()
{
    smart_shell_type_display_AP = create_text("AP <=", DUMB_SHELL_TYPE_LABEL_POS +
        SMART_SHELL_TYPE_LABEL_OFFSET_AP,
        SMART_SHELL_TYPE_LABEL_SIZE_CURRENT,
        SMART_SHELL_TYPE_LABEL_COLOR_CURRENT, true);

    smart_shell_type_display_HE = create_text("HE", DUMB_SHELL_TYPE_LABEL_POS +
        SMART_SHELL_TYPE_LABEL_OFFSET_HE,
        SMART_SHELL_TYPE_LABEL_SIZE_OTHER,
        SMART_SHELL_TYPE_LABEL_COLOR_OTHER, true);

    smart_shell_type_display_bullet = create_text("Bullet", DUMB_SHELL_TYPE_LABEL_POS +
        SMART_SHELL_TYPE_LABEL_OFFSET_BULLET,
        SMART_SHELL_TYPE_LABEL_SIZE_OTHER,
        SMART_SHELL_TYPE_LABEL_COLOR_OTHER, true);
}

inline void HUDSystem::highlight_HE()
{
    smart_shell_type_display_AP = create_text("AP", DUMB_SHELL_TYPE_LABEL_POS +
        SMART_SHELL_TYPE_LABEL_OFFSET_AP,
        SMART_SHELL_TYPE_LABEL_SIZE_OTHER,
        SMART_SHELL_TYPE_LABEL_COLOR_OTHER, true);

    smart_shell_type_display_HE = create_text("HE <=", DUMB_SHELL_TYPE_LABEL_POS +
        SMART_SHELL_TYPE_LABEL_OFFSET_HE,
        SMART_SHELL_TYPE_LABEL_SIZE_CURRENT,
        SMART_SHELL_TYPE_LABEL_COLOR_CURRENT, true);

    smart_shell_type_display_bullet = create_text("Bullet", DUMB_SHELL_TYPE_LABEL_POS +
        SMART_SHELL_TYPE_LABEL_OFFSET_BULLET,
        SMART_SHELL_TYPE_LABEL_SIZE_OTHER,
        SMART_SHELL_TYPE_LABEL_COLOR_OTHER, true);
}

inline void HUDSystem::highlight_bullet()
{
    smart_shell_type_display_AP = create_text("AP", DUMB_SHELL_TYPE_LABEL_POS +
        SMART_SHELL_TYPE_LABEL_OFFSET_AP,
        SMART_SHELL_TYPE_LABEL_SIZE_OTHER,
        SMART_SHELL_TYPE_LABEL_COLOR_OTHER, true);

    smart_shell_type_display_HE = create_text("HE", DUMB_SHELL_TYPE_LABEL_POS +
        SMART_SHELL_TYPE_LABEL_OFFSET_HE,
        SMART_SHELL_TYPE_LABEL_SIZE_OTHER,
        SMART_SHELL_TYPE_LABEL_COLOR_OTHER, true);

    smart_shell_type_display_bullet = create_text("Bullet <=", DUMB_SHELL_TYPE_LABEL_POS +
        SMART_SHELL_TYPE_LABEL_OFFSET_BULLET,
        SMART_SHELL_TYPE_LABEL_SIZE_CURRENT,
        SMART_SHELL_TYPE_LABEL_COLOR_CURRENT, true);
}

// create text entity
Entity HUDSystem::create_text(const std::string& content, vec2 position, 
                              float scale, vec3 color, bool centered) {
    Entity text_entity = Entity();
    
    // Add motion component
    Motion& motion = registry.motions.emplace(text_entity);
    motion.position = position;
    motion.scale = { scale, scale };
    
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
    
    return text_entity;
}
