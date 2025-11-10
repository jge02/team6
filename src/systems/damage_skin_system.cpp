#include "damage_skin_system.hpp"
#include "tiny_ecs_registry.hpp"

extern ECSRegistry registry;

void DamageSkinSystem::update(float elapsed_ms) {
    for (Entity e : registry.enemies.entities) {
        update_skin(e);
    }
}

void DamageSkinSystem::update_skin(Entity e) {
    if (!registry.survivables.has(e) ||
        !registry.renderRequests.has(e) ||
        !registry.damageSkins.has(e)) return;

    const Survivable& hp = registry.survivables.get(e);
    const DamageSkins& skins = registry.damageSkins.get(e);

    if (hp.max_health <= 0.f) return;

    const float ratio = hp.health / hp.max_health;

    int want = 0;

    if (ratio < skins.low_threshold)      want = 2;
    else if (ratio < skins.mid_threshold) want = 1;

    if (want == skins.stage) return;

    RenderRequest& rr = registry.renderRequests.get(e);
    switch (want) {
    case 2: rr.used_texture = skins.texture_2;    break;
    case 1: rr.used_texture = skins.texture_1;    break;
    default: rr.used_texture = skins.teture_normal; break;
    }

    registry.damageSkins.get(e).stage = want;
}
