#include "health_bar_system.hpp"
#include "tiny_ecs_registry.hpp"
#include <algorithm> // for std::min / std::max

extern ECSRegistry registry;

HealthBarSystem::HealthBarSystem() {}

Entity HealthBarSystem::create_bar_entity(Entity owner, const HealthBar& hb_cfg)
{
    Entity bar;

    Motion& m = registry.motions.emplace(bar);
    m.position = registry.motions.get(owner).position + hb_cfg.offset;
    m.angle = 0.f;
    m.velocity = { 0.f, 0.f };
    m.scale = hb_cfg.size;

    RenderRequest& req = registry.renderRequests.emplace(bar);
    req.used_texture = TEXTURE_ASSET_ID::TEXTURE_COUNT;  
    req.used_effect = EFFECT_ASSET_ID::EGG;
    req.used_geometry = GEOMETRY_BUFFER_ID::DEBUG_LINE;

    registry.colors.insert(bar, hb_cfg.full_color);

    Attach at;
    at.parent = owner;
    at.local_offset = hb_cfg.offset;
    at.local_angle = 0.f;
    at.inherit_position = true;
    at.inherit_angle = false;
    at.inherit_scale = Attach::ScaleInherit::None;
    at.base_scale = hb_cfg.size;
    registry.attaches.emplace(bar, at);

    RenderLayer& healthBarLayer = registry.renderLayers.emplace(bar);
    healthBarLayer.layer = GameConfig::LAYER_ENEMY_HP_LABELS;

    return bar;
}

void HealthBarSystem::update(float elapsed_ms)
{
    auto& cont = registry.healthBars;

    for (uint i = 0; i < cont.size(); ++i) {
        Entity owner = cont.entities[i];
        HealthBar& hb = cont.components[i];

        if (!registry.survivables.has(owner) || !registry.motions.has(owner))
            continue;

        if (!registry.motions.has(hb.bar_entity) ||
            !registry.attaches.has(hb.bar_entity) ||
            !registry.renderRequests.has(hb.bar_entity)) {
            hb.bar_entity = create_bar_entity(owner, hb);
        }

        const Survivable& s = registry.survivables.get(owner);
        float ratio = 0.f;
        if (s.max_health > 0.f) {
            ratio = s.health / s.max_health;
        }
        ratio = std::max(0.f, std::min(1.f, ratio));

        Entity bar = hb.bar_entity;
        vec2 new_size = { hb.size.x * ratio, hb.size.y };

        if (registry.attaches.has(bar)) {
            Attach& at = registry.attaches.get(bar);
            at.base_scale = new_size;
        }

        if (registry.motions.has(bar)) {
            Motion& bm = registry.motions.get(bar);
            bm.scale = new_size;
        }

        if (registry.colors.has(bar)) {
            vec3 col =
                hb.empty_color * (1.f - ratio) +
                hb.full_color * ratio;
            registry.colors.get(bar) = col;
        }
    }
}
