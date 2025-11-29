#include "attach_system.hpp"
#include "tiny_ecs_registry.hpp"
#include <cmath>

extern ECSRegistry registry;

static inline vec2 rotate(vec2 p, float a) {
    float c = std::cos(a), s = std::sin(a);
    return { p.x * c - p.y * s, p.x * s + p.y * c };
}

AttachSystem::AttachSystem() {}

void AttachSystem::update_attachment(float elapsed_ms) {
    auto& cont = registry.attaches;

    // Iterate backwards to safely remove elements
    for (int i = (int)cont.size() - 1; i >= 0; --i) {
        Entity child = cont.entities[i];
        Attach& at = cont.components[i];

        if (!registry.motions.has(at.parent)) {
            switch (at.on_parent_missing) {
            case Attach::OnParentMissing::DestroyWithParent:
                registry.remove_all_components_of(child);
                break;
            case Attach::OnParentMissing::DetachKeepWorld:
                registry.attaches.remove(child);
                break;
            case Attach::OnParentMissing::FreezeInPlace:
                break;
            }
        }
    }
    
    // Update positions of all remaining valid attachments
    for (uint i = 0; i < cont.size(); ++i) {
        Entity child = cont.entities[i];
        Attach& at = cont.components[i];
        
        // Skip if parent is missing (should not happen, good practice)
        if (!registry.motions.has(at.parent))
            continue;
        if (!registry.motions.has(child))
            continue;

        Motion& cm = registry.motions.get(child); //child's motion
        const Motion& pm = registry.motions.get(at.parent); // parent's motion

        vec2 local = at.local_offset; // local offset of child compare to parent
        vec2 childScale = at.base_scale;
        switch (at.inherit_scale) {
            case Attach::ScaleInherit::None:
                break;
            case Attach::ScaleInherit::Multiply:
                local *= vec2(std::fabs(pm.scale.x), std::fabs(pm.scale.y));
                childScale *= vec2(std::fabs(pm.scale.x), std::fabs(pm.scale.y));
                break;
        case Attach::ScaleInherit::FlipXOnly:
                if (pm.scale.x < 0.f) { local.x = -local.x; childScale.x = -std::fabs(childScale.x); }
                else { childScale.x = std::fabs(childScale.x); }
                break;
        }

        if (at.inherit_position) {
            if (at.inherit_angle) {
                cm.position = pm.position + rotate(local, pm.angle);
            }
            else {
                cm.position = pm.position + local;
            }
            // Match velocity with parent to avoid desynchronization during physics
            cm.velocity = pm.velocity;
        }

        cm.angle = (at.inherit_angle ? pm.angle : 0.f) + at.local_angle;
        cm.scale = childScale;
    }
}
