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


        //Calculate Each untitly socre 
        float new_attack = eval_attack(ai);
        float new_chase = eval_chase(ai);
        float new_retreat = eval_retreat(ai);
        float new_dodge = eval_dodge(ai);

        // Exponential Moving Average
        float a = ai.smooth_alpha; 
        ai.attack_score = (1 - a) * ai.attack_score + a * new_attack;
        ai.chase_score = (1 - a) * ai.chase_score + a * new_chase;
        ai.retreat_score = (1 - a) * ai.retreat_score + a * new_retreat;
        ai.dodge_score = (1 - a) * ai.dodge_score + a * new_dodge;

        //Evaluate candidate intents (utility values)
        struct Candidate { AIIntent intent; float score; };
        std::vector<Candidate> cands = {
            {AIIntent::ATTACK,  ai.attack_score},
            {AIIntent::CHASE,   ai.chase_score},
            {AIIntent::RETREAT, ai.retreat_score},
            {AIIntent::DODGE,   ai.dodge_score}
        };
		printf("E: %d attack_score: %.2f chase_score: %.2f retreat_score: %.2f dodge_score: %.2f | I: %d\n",e.id, ai.attack_score, ai.chase_score, ai.retreat_score, ai.dodge_score,(int)ai.intent);

     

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
    float total_threat = 0.f;


    for (Entity b : registry.bullets.entities) {
        if (!registry.motions.has(b)) continue;
        Bullet& bullet = registry.bullets.get(b);
		if (bullet.owner != player) continue;   // ignore enemy bullets
        const Motion& m = registry.motions.get(b);
        float d = length(m.position - motion.position);
		if (d < motion.scale.y / 2) continue; // ignore bullets inside the entity
        total_threat += 1.f - clamp(d / 400, 0.f, 1.f);
        
    }
    // The closer a bullets are, the higher the threat value
    float threat = 1.f - exp(-1.2f * total_threat);
    return threat;
}

// Utility scoring functions
float AISystem::eval_attack(const AIComponent& ai) const {
    // High when player is close, HP is high, and danger is low
    float close = 1.f - ai.dist_norm;
    return 0.6f * ai.hp_norm +
        0.5f * close -
        0.8f * ai.incoming_threat;
}

float AISystem::eval_retreat(const AIComponent& ai) const {
    // High when HP is low or threats are nearby
    return (1.f - ai.hp_norm) * 0.6f +
        ai.incoming_threat * 0.2f +
        ai.dist_norm * 0.2f; // 远也说明暂时能逃
}

float AISystem::eval_chase(const AIComponent& ai) const {
    // High when the player is far but environment is safe
    return 0.f;
}
float AISystem::eval_dodge(const AIComponent& ai) const {
    // High when bullets are close
    return 0.f;
}
