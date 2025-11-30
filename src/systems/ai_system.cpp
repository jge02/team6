// internal
#include "ai_system.hpp"
#include "tiny_ecs_registry.hpp"
#include <algorithm>
#include <cmath>
#include "decision_tree.hpp"

extern ECSRegistry registry;
using namespace GameConfig::AI;

AISystem::AISystem() : decision_tree_root(nullptr) {
    decision_tree_root = build_decision_tree();
}

AISystem::~AISystem() {
    if (decision_tree_root) {
        free_decision_tree(decision_tree_root);
        decision_tree_root = nullptr;
    }
}

static const char* intent_name(AIIntent i) {
    switch (i) {
    case AIIntent::ATTACK:  return "ATTACK";
    case AIIntent::CHASE:   return "CHASE";
    case AIIntent::RETREAT: return "RETREAT";
    case AIIntent::DODGE:   return "DODGE";
    default:                return "UNKNOWN";
    }
}

AIIntent AISystem::rule_based_decision(const AIComponent& ai) const
{
    return evaluate_tree(decision_tree_root, ai);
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

        if (registry.deadlys.has(player)) {
            ai.intent = AIIntent::ATTACK;
            continue;
        }

        // Decision interval control
        ai.decision_timer_ms += elapsed_ms;
        if (ai.decision_timer_ms < ai.decide_interval_ms)
            continue;
        ai.decision_timer_ms = 0.f;

        // Update perception
        if (registry.survivables.has(e))
        {
            Survivable& s = registry.survivables.get(e);
            ai.hp_norm = s.health / (float)s.max_health;
        }

        float dist = length(player_motion.position - motion.position);
        ai.dist_norm = clamp(dist / WINDOW_HEIGHT_PX, 0.f, 1.f);
        ai.incoming_threat = compute_threat(e, motion, player);

        // Compute utility values
        float new_attack = eval_attack(ai);
        float new_chase = eval_chase(ai);
        float new_retreat = eval_retreat(ai);
        float new_dodge = eval_dodge(ai);

        // Smooth transitions (Exponential Moving Average)
        float a = ai.smooth_alpha;
        ai.attack_score = (1 - a) * ai.attack_score + a * new_attack;
        ai.chase_score = (1 - a) * ai.chase_score + a * new_chase;
        ai.retreat_score = (1 - a) * ai.retreat_score + a * new_retreat;
        ai.dodge_score = (1 - a) * ai.dodge_score + a * new_dodge;

        // Evaluate the best intent
        struct Candidate { AIIntent intent; float score; };
        std::vector<Candidate> cands = {
            {AIIntent::ATTACK,  ai.attack_score},
            {AIIntent::CHASE,   ai.chase_score},
            {AIIntent::RETREAT, ai.retreat_score},
            {AIIntent::DODGE,   ai.dodge_score}
        };

        // Decision tree guidance
        AIIntent rule_intent = rule_based_decision(ai);

        // Add hysteresis and noise
        for (auto& c : cands)
        {
            c.score += hysteresis(c.intent, ai.last_intent, ai.hysteresis_bonus);
            c.score += ((rand() / (float)RAND_MAX) - 0.5f) * ai.noise_amp;
            if (c.intent == rule_intent)
                c.score += 0.25f; // Bias toward rule-based decision
        }

        // Select maximum score
        auto best = std::max_element(cands.begin(), cands.end(),
            [](auto& a, auto& b) { return a.score < b.score; });

        ai.intent = best->intent;
        ai.last_intent = ai.intent;

        // Predict player's future position (for aiming)
        vec2 player_vel = player_motion.velocity;
        float bullet_speed = 600.f;
        float dist_to_player = length(player_motion.position - motion.position);
        float time_to_reach = dist_to_player / bullet_speed;
        ai.target_position = player_motion.position + player_vel * time_to_reach;

        // Debug print
      /*  printf("E:%d atk:%.2f cha:%.2f ret:%.2f dod:%.2f | HP:%.2f Dist:%.2f Th:%.2f | I:%s\n",
            (int)e, ai.attack_score, ai.chase_score, ai.retreat_score, ai.dodge_score,
            ai.hp_norm, ai.dist_norm, ai.incoming_threat, intent_name(ai.intent));*/
    }
}


// Hysteresis (add bias toward maintaining current intent)
float AISystem::hysteresis(AIIntent current, AIIntent last, float bonus) const
{
    return (current == last) ? bonus : 0.f;
}


// Compute threat based on nearby bullets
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
        if (d > motion.scale.y + 50.f) continue;
        total_threat += 1.f - clamp(d / (motion.scale.y + 50.f), 0.f, 1.f);
    }
    return 1.f - exp(-THREAT_SENSITIVITY * total_threat);
}


// Utility scoring functions (3-variable model)


// ATTACK (Patrol): High HP & Low threat & Far distance
float AISystem::eval_attack(const AIComponent& ai) const
{
    const Rewards& R = ai.rewards;
    float u = 0.f;

    float safe_zone = (1.f - ai.incoming_threat);
    float far_distance = ai.dist_norm; // Farther �� more likely to patrol
    float healthy = ai.hp_norm;

    u += R.survival * healthy * safe_zone * 0.5f;
    u += (1.f - R.aggression) * far_distance * 0.3f;
    return clamp(u, 0.f, 1.f);
}

// CHASE: Close distance + Healthy + Low threat
float AISystem::eval_chase(const AIComponent& ai) const
{
    const Rewards& R = ai.rewards;
    float close = (1.f - ai.dist_norm);
    float healthy = ai.hp_norm;
    float safe = (1.f - ai.incoming_threat);

    float u = R.aggression * close * healthy * safe;
    return clamp(u, 0.f, 1.f);
}

// DODGE: High threat + Strong survival instinct
float AISystem::eval_dodge(const AIComponent& ai) const
{
    const Rewards& R = ai.rewards;
    float t = clamp(ai.incoming_threat, 0.f, 1.f);
    float threat_curve = 1.f / (1.f + exp(-THREAT_SIGMOID_SHARPNESS * (t - THREAT_SIGMOID_CENTER)));

    float u = 0.f;
    u += R.fear * threat_curve * 1.6f;
    u += R.survival * threat_curve * 0.5f;
    return clamp(u, 0.f, 1.f);
}

// RETREAT: Low HP or extremely high threat
float AISystem::eval_retreat(const AIComponent& ai) const
{
    const Rewards& R = ai.rewards;
    float low_hp = (1.f - ai.hp_norm);
    float danger = ai.incoming_threat;

    float u = R.fear * (0.5f * danger + 0.5f * low_hp);
    u += R.survival * low_hp * 0.8f;
    return clamp(u, 0.f, 1.f);
}
namespace AIPrototypes {

    AIComponent create_ai(EnemyType type)
    {
        AIComponent ai;
        ai.type = type;

        switch (type)
        {
        case EnemyType::HELLDOG:
            ai.rewards.aggression = HELLDOG_AGGRESSION;
            ai.rewards.fear = HELLDOG_FEAR;
            ai.rewards.survival = HELLDOG_SURVIVAL;
            ai.hysteresis_bonus = HYSTERESIS_BOUNS;
            ai.noise_amp = NOISE_AMP;
            ai.smooth_alpha = HELLDOG_SMOOTH_ALPHA;
            ai.decide_interval_ms = HELLDOG_DECIDE_INTERVAL_MS;
            break;

        case EnemyType::CRUISER:
            ai.rewards.aggression = CRUISER_AGGRESSION;
            ai.rewards.fear = CRUISER_FEAR;
            ai.rewards.survival = CRUISER_SURVIVAL;
            ai.hysteresis_bonus = HYSTERESIS_BOUNS;
            ai.noise_amp = NOISE_AMP;
            ai.smooth_alpha = CRUISER_SMOOTH_ALPHA;
            ai.decide_interval_ms = CRUISER_DECIDE_INTERVAL_MS;
            break;

        case EnemyType::WARSHIP_CARRIER:
            ai.rewards.aggression = WARSHIP_AGGRESSION;
            ai.rewards.fear = WARSHIP_FEAR;
            ai.rewards.survival = WARSHIP_SURVIVAL;
            ai.hysteresis_bonus = HYSTERESIS_BOUNS;
            ai.noise_amp = NOISE_AMP;
            ai.smooth_alpha = WARSHIP_SMOOTH_ALPHA;
            ai.decide_interval_ms = WARSHIP_DECIDE_INTERVAL_MS;
            break;
        }

        return ai;
    }

} // namespace AIPrototypes