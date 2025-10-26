// internal
#include "ai_system.hpp"
#include "tiny_ecs_registry.hpp"
#include <algorithm>
#include <cmath>

extern ECSRegistry registry;

AISystem::AISystem() {}
static const char* intent_name(AIIntent i) {
    switch (i) {
    case AIIntent::ATTACK:  return "ATTACK";
    case AIIntent::CHASE:   return "CHASE";
    case AIIntent::RETREAT: return "RETREAT";
    case AIIntent::DODGE:   return "DODGE";
    default:                return "UNKNOWN";
    }
}

// Main decision update for all AI entities

void AISystem::update_decision(float elapsed_ms, Entity player)
{
    if (!registry.motions.has(player))
        return;

    Motion& player_motion = registry.motions.get(player);

    for (Entity e : registry.aiComponents.entities)
    {
        if (!registry.motions.has(e))
            continue;

        AIComponent& ai = registry.aiComponents.get(e);
        Motion& motion = registry.motions.get(e);

        // Immediate DODGE if danger extreme
        if (ai.incoming_threat > 0.8f)
        {
            ai.intent = AIIntent::DODGE;
            ai.last_intent = ai.intent;
            continue;
        }

        // Decision timing
        ai.decision_timer_ms += elapsed_ms;
        if (ai.decision_timer_ms < ai.decide_interval_ms)
            continue;
        ai.decision_timer_ms = 0.f;

        // Perception update
        if (registry.survivables.has(e))
        {
            Survivable& s = registry.survivables.get(e);
            ai.hp_norm = s.health / (float)s.max_health;
        }

        float dist = length(player_motion.position - motion.position);
        ai.dist_norm = clamp(dist / WINDOW_HEIGHT_PX, 0.f, 1.f);
        ai.incoming_threat = compute_threat(e, motion, player);

        // Compute utilities
        float new_attack = eval_attack(ai);
        float new_chase = eval_chase(ai);
        float new_retreat = eval_retreat(ai);
        float new_dodge = eval_dodge(ai);

        // Smooth transitions (EMA)
        float a = ai.smooth_alpha;
        ai.attack_score = (1 - a) * ai.attack_score + a * new_attack;
        ai.chase_score = (1 - a) * ai.chase_score + a * new_chase;
        ai.retreat_score = (1 - a) * ai.retreat_score + a * new_retreat;
        ai.dodge_score = (1 - a) * ai.dodge_score + a * new_dodge;

        // Evaluate best intent
        struct Candidate { AIIntent intent; float score; };
        std::vector<Candidate> cands = {
            {AIIntent::ATTACK,  ai.attack_score},
            {AIIntent::CHASE,   ai.chase_score},
            {AIIntent::RETREAT, ai.retreat_score},
            {AIIntent::DODGE,   ai.dodge_score}
        };

        // Add hysteresis and noise
        for (auto& c : cands)
        {
            c.score += hysteresis(c.intent, ai.last_intent, ai.hysteresis_bonus);
            c.score += ((rand() / (float)RAND_MAX) - 0.5f) * ai.noise_amp;
        }

        // Select max
        auto best = std::max_element(cands.begin(), cands.end(),
            [](auto& a, auto& b) { return a.score < b.score; });

        ai.intent = best->intent;
        ai.last_intent = ai.intent;

        // Predict player position
        vec2 player_vel = player_motion.velocity;
        float bullet_speed = 600.f;
        float dist_to_player = length(player_motion.position - motion.position);
        float time_to_reach = dist_to_player / bullet_speed;
        ai.target_position = player_motion.position + player_vel * time_to_reach;

        // Debug print
       /* printf("E:%d atk:%.2f cha:%.2f ret:%.2f dod:%.2f | HP:%.2f Dist:%.2f Th:%.2f | I:%s\n",
            (int)e, ai.attack_score, ai.chase_score, ai.retreat_score, ai.dodge_score,
            ai.hp_norm, ai.dist_norm, ai.incoming_threat, intent_name(ai.intent));*/
    }
}


// Hysteresis

float AISystem::hysteresis(AIIntent current, AIIntent last, float bonus) const
{
    return (current == last) ? bonus : 0.f;
}


// Compute bullet threat

float AISystem::compute_threat(Entity e, const Motion& motion, Entity& player) const
{
    float total_threat = 0.f;
    for (Entity b : registry.shells.entities)
    {
        if (!registry.motions.has(b)) continue;
        Shell& bullet = registry.shells.get(b);
        if (bullet.owner != player) continue;

        const Motion& m = registry.motions.get(b);
        float d = length(m.position - motion.position);
        if (d > motion.scale.y + 50.f ) continue;
        total_threat += 1.f - clamp(d / (motion.scale.y + 50.f), 0.f, 1.f);
    }
  /*  return 1.f - exp(-1.2f * total_threat);*/
    return 0;
}


// Utility scoring functions (3-variable model)


// Attack: close, safe, healthy
float AISystem::eval_attack(const AIComponent& ai) const
{
    const Rewards& R = ai.rewards;
    float hit_chance = (1.f - ai.dist_norm) * (1.f - ai.incoming_threat);

    float u = 0.f;
    u += R.aggression * hit_chance;
    u += R.fear * ai.incoming_threat;
    u += R.survival * (1.f - ai.hp_norm);
    return u;
}

// Chase: far but safe
float AISystem::eval_chase(const AIComponent& ai) const
{
    const Rewards& R = ai.rewards;
    float chase_factor = ai.dist_norm * (1.f - ai.incoming_threat);

    float u = 0.f;
    u += R.aggression * chase_factor;
    u += R.survival * (1.f - ai.hp_norm) * 0.5f;
    return u;
}

// Retreat: low HP or danger
float AISystem::eval_retreat(const AIComponent& ai) const
{
    const Rewards& R = ai.rewards;
    float retreat_factor = ai.incoming_threat * 0.6f + (1.f - ai.hp_norm) * 0.4f;

    float u = 0.f;
    u += R.fear * retreat_factor;
    u += R.survival * (1.f - ai.hp_norm);
    return u;
}

// Dodge: extreme danger
float AISystem::eval_dodge(const AIComponent& ai) const
{
    const Rewards& R = ai.rewards;
    float u = 0.f;
    u += R.fear * ai.incoming_threat * 1.4f;
    return u;
}
