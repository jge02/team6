// internal
#include "ai_system.hpp"
#include "tiny_ecs_registry.hpp"
#include <algorithm>
#include <cmath>

extern ECSRegistry registry;

AISystem::AISystem() {}

void AISystem::update_decision(float elapsed_ms, Entity player) {
    if (!registry.motions.has(player))
        return;

    Motion& player_motion = registry.motions.get(player);

    // Iterate through all entities that have AI components
    for (Entity e : registry.aiComponents.entities) {
        if (!registry.motions.has(e)) continue;

        AIComponent& ai = registry.aiComponents.get(e);
        Motion& motion = registry.motions.get(e);

        //Update decision timer
        ai.decision_timer_ms += elapsed_ms;
        if (ai.decision_timer_ms < ai.decide_interval_ms)
            continue; // not time to think yet
        ai.decision_timer_ms = 0.f;

        //Update perception signals
        if (registry.survivables.has(e)) {
            Survivable& s = registry.survivables.get(e);
            ai.hp_norm = s.health / (float)s.max_health;
        }

        float dist = length(player_motion.position - motion.position);
        ai.dist_norm = clamp(dist / WINDOW_HEIGHT_PX, 0.f, 1.f); // normalize by vision range

        ai.incoming_threat = compute_threat(e, motion, player);

        //Evaluate candidate intents (utility values)
        struct Candidate { AIIntent intent; float score; };
        std::vector<Candidate> cands = {
            {AIIntent::ATTACK,  eval_attack(ai)},
            {AIIntent::CHASE,   eval_chase(ai)},
            {AIIntent::RETREAT, eval_retreat(ai)},
            {AIIntent::DODGE,   eval_dodge(ai)}
        };

        // Apply hysteresis bonus + random noise
        for (auto& c : cands) {
            c.score += hysteresis(c.intent, ai.last_intent, ai.hysteresis_bonus);
            c.score += ((rand() / (float)RAND_MAX) - 0.5f) * ai.noise_amp;
        }

        // Pick the best-scoring inten
        auto best = std::max_element(cands.begin(), cands.end(),
            [](auto& a, auto& b) { return a.score < b.score; });

        ai.intent = best->intent;
        ai.last_intent = ai.intent;

        //Predict player future position for aiming
        vec2 player_vel = player_motion.velocity;
        float bullet_speed = 600.f;
        float dist_to_player = length(player_motion.position - motion.position);
        float time_to_reach = dist_to_player / bullet_speed;
        ai.target_position = player_motion.position + player_vel * time_to_reach;
    }
}

// Add score bonus if same as previous intent
float AISystem::hysteresis(AIIntent current, AIIntent last, float bonus) const {
    return (current == last) ? bonus : 0.f;
}

// Compute threat level from nearby bullets
float AISystem::compute_threat(Entity e, const Motion& motion, Entity& player) const {
    float min_dist = 1e6f;
    for (Entity b : registry.bullets.entities) {
        if (!registry.motions.has(b)) continue;

        Bullet& bullet = registry.bullets.get(b);
		if (bullet.owner != player) continue; // ignore enemy bullets
	
        const Motion& m = registry.motions.get(b);

        float d = length(m.position - motion.position);
        if (d < min_dist) min_dist = d;
    }
    // The closer a bullet is, the higher the threat value
    float threat = 1.f - clamp(min_dist / 400.f, 0.f, 1.f);
    return threat;
}

// Utility scoring functions
float AISystem::eval_attack(const AIComponent& ai) const {
    // High when player is close, HP is high, and danger is low
    return (1.f - ai.dist_norm) * 0.6f
        + ai.hp_norm * 0.3f
        - ai.incoming_threat * 0.5f;
}

float AISystem::eval_retreat(const AIComponent& ai) const {
    // High when HP is low or threats are nearby
    return ai.incoming_threat * 0.7f
        + (1.f - ai.hp_norm) * 0.4f;
}

float AISystem::eval_chase(const AIComponent& ai) const {
    // High when the player is far but environment is safe
    return ai.dist_norm * 0.8f
        * (1.f - ai.incoming_threat);
}

float AISystem::eval_dodge(const AIComponent& ai) const {
    // High when bullets are close
    return ai.incoming_threat * 0.9f;
}
