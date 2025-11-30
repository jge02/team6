#include "hud_system.hpp"
#include "render_system.hpp"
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
    , shell_icon_ap(Entity())
    , shell_icon_he(Entity())
    , shell_icon_bullet(Entity())
    , accumulated_enemy_hp_time(0.f)
	, popup(Entity())
    , drifting_text(Entity())
    , freeze_timer_text(Entity())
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
    process_popup_events();
    update_popups(elapsed_ms);

    // Update Drifting Text
    if (registry.driftings.has(player))
    {
        if (!registry.motions.has(drifting_text))
        {
            // Create text if not exists
            drifting_text = create_text("DRIFTING",
                                        vec2(WINDOW_WIDTH_PX / 2.f, WINDOW_HEIGHT_PX - 100.f),
                                        1.5f, vec3(1.f, 1.f, 1.f), true);
        }

        // Blink effect
        drifting_text_timer += elapsed_ms;
        if (drifting_text_timer > 200.f) // Color switch time, ms
        { 
            drifting_text_timer = 0.f;
            if (registry.texts.has(drifting_text))
            {
                Text &text = registry.texts.get(drifting_text);
                // Toggle between colors
                if (text.color.y > 0.5f)    // Currently White? (partial check)
                {
                    text.color = vec3(1.f, 0.2f, 0.2f); // Reddish
                }
                else
                {
                    text.color = vec3(1.f, 1.f, 1.f); // White
                }
            }
        }
    }
    else
    {
        if (registry.motions.has(drifting_text))
        {
            registry.remove_all_components_of(drifting_text);
            drifting_text = Entity();
        }
    }
}
void HUDSystem::initialize_icon(RenderSystem* renderer, Entity player, ScoreSystem* score_system) {
    // ========= shell icon (picture) =========
    // AP icon
    shell_icon_ap = create_sprite(renderer,
        TEXTURE_ASSET_ID::ICON_AP,
        SHELL_ICON_BASE_POS + SHELL_ICON_OFFSET_AP,
        SHELL_ICON_SIZE_CURRENT,
        SHELL_ICON_OPACITY);

    // HE icon
    shell_icon_he = create_sprite(renderer,
        TEXTURE_ASSET_ID::ICON_HE,
        SHELL_ICON_BASE_POS + SHELL_ICON_OFFSET_HE,
        SHELL_ICON_SIZE_OTHER,
        SHELL_ICON_OPACITY);

    // Bullet icon
    shell_icon_bullet = create_sprite(renderer,
        TEXTURE_ASSET_ID::ICON_BULLET,
        SHELL_ICON_BASE_POS + SHELL_ICON_OFFSET_BULLET,
        SHELL_ICON_SIZE_OTHER,
        SHELL_ICON_OPACITY);
}
void HUDSystem::initialize_hud(RenderSystem* renderer, Entity player, ScoreSystem* score_system) {
    // Clear any existing HUD elements
    clear_all();

    // Initialize FPS display if enabled
    if (is_fps_shown) {
        dumb_fps_display = create_text(DUMB_FPS_LABEL_PREFIX,
            DUMB_FPS_LABEL_POS, DUMB_FPS_LABEL_SIZE, DUMB_FPS_LABEL_COLOR, true);

        smart_fps_display = create_text(std::to_string((int)current_fps),
            DUMB_FPS_LABEL_POS + SMART_FPS_LABEL_OFFSET, SMART_FPS_LABEL_SIZE, SMART_FPS_LABEL_COLOR, true);
    }
    // ========= shell icon (picture) =========
    initialize_icon(  renderer,  player,   score_system);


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
            std::to_string((int)survivable.max_health), DUMB_PLAYER_HP_LABEL_POS + SMART_PLAYER_HP_LABEL_OFFSET, SMART_PLAYER_HP_LABEL_SIZE, SMART_PLAYER_HP_LABEL_COLOR_NORMAL, true);
    }
}
void HUDSystem::update_shell_type_display(ShellType shell_type) {
    switch (shell_type) {
    case ShellType::AP:
        select_shell_icon(shell_icon_ap);
        break;
    case ShellType::HE:
        select_shell_icon(shell_icon_he);
        break;
    case ShellType::Bullet:
        select_shell_icon(shell_icon_bullet);
        break;
    default:
        break;
    }
}

void HUDSystem::toggle_fps_display() {
    is_fps_shown = !is_fps_shown;

    if (!is_fps_shown) {
        registry.remove_all_components_of(dumb_fps_display);
        registry.remove_all_components_of(smart_fps_display);
        dumb_fps_display = smart_fps_display = Entity();
    }
    else {
        fps_needs_update = true;
    }
}

void HUDSystem::clear_all() {
    registry.remove_all_components_of(dumb_fps_display);
    registry.remove_all_components_of(smart_fps_display);
    registry.remove_all_components_of(dumb_player_health_display);
    registry.remove_all_components_of(smart_player_health_display);
    registry.remove_all_components_of(dumb_points_display);
    registry.remove_all_components_of(smart_points_display);

    registry.remove_all_components_of(shell_icon_ap);
    registry.remove_all_components_of(shell_icon_he);
    registry.remove_all_components_of(shell_icon_bullet);

    registry.remove_all_components_of(popup);
    registry.remove_all_components_of(drifting_text);
    registry.remove_all_components_of(freeze_timer_text);

    dumb_fps_display = smart_fps_display = Entity();
    dumb_player_health_display = smart_player_health_display = Entity();
    dumb_points_display = smart_points_display = Entity();

    shell_icon_ap = shell_icon_he = shell_icon_bullet = Entity();
	popup = Entity();
    drifting_text = Entity();
    freeze_timer_text = Entity();
}

// ========== Private Helpers ==========

void HUDSystem::update_fps_counter(float elapsed_ms) {
    accumulated_fps_time += elapsed_ms;
    frame_count++;

    if (accumulated_fps_time >= FPS_UPDATE_INTERVAL_MS) {
        current_fps = static_cast<float>(frame_count) / (accumulated_fps_time / 1000.f);
        accumulated_fps_time = 0.f;
        frame_count = 0;
        fps_needs_update = true;
    }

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
    if (!registry.survivables.has(player)) return;

    const Survivable& survivable = registry.survivables.get(player);
    if (survivable.health == previous_player_health &&
        survivable.max_health == previous_player_max_health) {
        return;
    }

    registry.remove_all_components_of(smart_player_health_display);

    // clamp health >= 0
    int display_health = static_cast<int>(std::max(0.f, survivable.health));
    int display_max_health = static_cast<int>(survivable.max_health);
	vec3 HP_font_color = (survivable.health <= SMART_PLAYER_HP_LOW_HP_PROP_THRESHOLD * PLAYER_MAX_HEALTH
        || survivable.health <= SMART_PLAYER_HP_LOW_HP_ABSOLUTE_THRESHOLD) ? 
        SMART_PLAYER_HP_LABEL_COLOR_LOW_HP : SMART_PLAYER_HP_LABEL_COLOR_NORMAL;

    smart_player_health_display = create_text(
        std::to_string(display_health) + "/" + std::to_string(display_max_health),
        DUMB_PLAYER_HP_LABEL_POS + SMART_PLAYER_HP_LABEL_OFFSET,
        SMART_PLAYER_HP_LABEL_SIZE, HP_font_color, true);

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
        if (!registry.motions.has(enemy) || !registry.survivables.has(enemy)) continue;

        if (registry.enemies.has(enemy) && registry.enemies.get(enemy).type == EnemyType::BOSS_MODULE
            && registry.enemies.get(enemy).display_health == false) {
            continue;
        }

        const Survivable& survivable = registry.survivables.get(enemy);
        std::string hp_text = std::to_string(static_cast<int>(survivable.health)) + "/" +
            std::to_string(static_cast<int>(survivable.max_health));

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
        }
        else {
            const Motion& motion = registry.motions.get(enemy);
            Entity label = create_text(
                hp_text,
                motion.position + ENEMY_HP_LABEL_OFFSET,
                ENEMY_HP_LABEL_SIZE,
                ENEMY_HP_LABEL_COLOR,
                true
            );

            // Layer for enemy HP labels (below HUD but above game entities)
            if (registry.renderLayers.has(label)) {
                registry.renderLayers.get(label).layer = LAYER_ENEMY_HP_LABELS;
            }

            EnemyHPLabel& hp_label = registry.enemyHPLabels.emplace(label);
            hp_label.enemy = enemy;

            Attach& attach = registry.attaches.emplace(label);
            attach.parent = enemy;
            attach.local_offset = ENEMY_HP_LABEL_OFFSET;
            attach.on_parent_missing = Attach::OnParentMissing::DestroyWithParent;
            attach.inherit_position = true;
            attach.inherit_angle = false;
        }
    }
}

// === shared helpers ===

Entity HUDSystem::create_text(const std::string& content, vec2 position,
    float scale, vec3 color, bool centered) {
    Entity text_entity = Entity();

    // Motion
    Motion& motion = registry.motions.emplace(text_entity);
    motion.position = position;
    motion.scale = { scale, scale };

    // Text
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

    // Add render layer - HUD texts should be on top
    RenderLayer& layer = registry.renderLayers.emplace(text_entity);
    layer.layer = LAYER_HUD;

    return text_entity;
}

Entity HUDSystem::create_sprite(RenderSystem* renderer, TEXTURE_ASSET_ID tex,
    vec2 position, vec2 size, float opacity) {

    Entity e;

    Mesh& mesh = renderer->getMesh(GEOMETRY_BUFFER_ID::SPRITE);
    registry.meshPtrs.emplace(e, &mesh);

    // Motion
    Motion& m = registry.motions.emplace(e);
    m.position = position;
    m.angle = 0.f;
    m.velocity = { 0.f, 0.f };
    m.scale = size;

    // Render
    registry.renderRequests.insert(e,
        { tex, EFFECT_ASSET_ID::TEXTURED, GEOMETRY_BUFFER_ID::SPRITE });

    // Add render layer - HUD sprites should be on top
    RenderLayer& layer = registry.renderLayers.emplace(e);
    layer.layer = LAYER_HUD;

    // Add opacity if not 100% opaque
    if (opacity < 1.0f) {
        FlickerOpacity& flicker = registry.flickerOpacities.emplace(e);
        flicker.alpha = opacity;
        flicker.minimum_alpha = opacity;
        flicker.maximum_alpha = opacity;
        flicker.enabled = false; // Not flickering, fixed opacity
    }

    return e;
}

void HUDSystem::select_shell_icon(Entity icon) {
    auto set_scale = [&](Entity e, vec2 s) {
        if (registry.motions.has(e)) registry.motions.get(e).scale = s;
        };

    set_scale(shell_icon_ap, SHELL_ICON_SIZE_OTHER);
    set_scale(shell_icon_he, SHELL_ICON_SIZE_OTHER);
    set_scale(shell_icon_bullet, SHELL_ICON_SIZE_OTHER);

    set_scale(icon, SHELL_ICON_SIZE_CURRENT);
}

void HUDSystem::process_popup_events() {
    for (int i = (int)registry.damageEvents.size() - 1; i >= 0; --i) {
        Entity damage_event_e = registry.damageEvents.entities[i];
        DamageEvent& damage_event = registry.damageEvents.components[i];
        if (damage_event.amount == 0) {
            registry.damageEvents.remove(damage_event_e);
            continue;
        }
        bool is_heal = damage_event.amount < 0;
        int abs_amount = is_heal ? -damage_event.amount : damage_event.amount;
        std::string sign = is_heal ? "+" : "-";
        std::string text = sign + std::to_string(abs_amount);
        vec2 start_pos = damage_event.position + vec2({0.f, -60.f});
        vec3 color = is_heal ? vec3({0.2f, 1.0f, 0.2f}) : vec3({1.0f, 0.2f, 0.2f});
        Entity popup = create_text(text, start_pos, 1.2f, color, true);
        if (registry.renderLayers.has(popup)) {
            registry.renderLayers.get(popup).layer = LAYER_HUD;
        }
        registry.damagePopups.emplace(popup);
        FlickerOpacity& damage_popup_flicker = registry.flickerOpacities.emplace(popup);
        damage_popup_flicker.alpha = 1.0f;
        damage_popup_flicker.minimum_alpha = 0.0f;
        damage_popup_flicker.maximum_alpha = 1.0f;
        damage_popup_flicker.enabled = false;
        registry.damageEvents.remove(damage_event_e);
    }
}

void HUDSystem::update_popups(float elapsed_ms) {
    for (int i = (int)registry.damagePopups.size() - 1; i >= 0; --i) {
        popup = registry.damagePopups.entities[i];
        DamagePopup& damage_popup = registry.damagePopups.components[i];
        if (registry.motions.has(popup)) {
            Motion& m = registry.motions.get(popup);
            m.position.y += damage_popup_rise_speed * (elapsed_ms / 1000.f);
        }
        if (registry.flickerOpacities.has(popup)) {
            FlickerOpacity& damage_popup_flicker = registry.flickerOpacities.get(popup);
            float alpha = glm::clamp(damage_popup.remaining_ms / 1500.f, 0.f, 1.f);
            damage_popup_flicker.alpha = alpha;
            damage_popup_flicker.minimum_alpha = alpha;
            damage_popup_flicker.maximum_alpha = alpha;
            damage_popup_flicker.enabled = false;
        }
        damage_popup.remaining_ms -= elapsed_ms;
        if (damage_popup.remaining_ms <= 0.f) {
            registry.remove_all_components_of(popup);
        }
    }
}

void HUDSystem::update_freeze_timer(float time_left_ms) {
    int seconds_left = (int)ceil(time_left_ms / 1000.f);
    std::string text_content = "FREEZING:" + std::to_string(seconds_left) + "s";
    
    if (registry.texts.has(freeze_timer_text)) {
        registry.texts.get(freeze_timer_text).content = text_content;
    } else {
        // Create text if it doesn't exist
        freeze_timer_text = create_text(text_content,
            vec2(WINDOW_WIDTH_PX / 2.f, WINDOW_HEIGHT_PX - 25.f),
            1.5f, vec3(1.0f, 1.0f, 1.0f), true); // White
    }
}

void HUDSystem::remove_freeze_timer() {
    if (registry.motions.has(freeze_timer_text)) {
        registry.remove_all_components_of(freeze_timer_text);
        freeze_timer_text = Entity();
    }
}
