#include "movement_system.hpp"
#include "input_system.hpp"
#include "world_init.hpp"
#include "tiny_ecs_registry.hpp"
#include "game_config.hpp"
#include "components.hpp"  
#include <cmath>
#include <algorithm>

using namespace GameConfig;

extern ECSRegistry registry;

MovementSystem::MovementSystem(std::default_random_engine *rng)
    : rng(rng), uniform_dist(0.f, 1.f), prev_velocity_of_enemy(0.0f, CRUISER_MOVE_SPEED) {}

void MovementSystem::update_player_movement(Entity player, InputSystem *input_system, float elapsed_ms,
                                            float window_width, float window_height)
{
    if (!registry.motions.has(player))
        return;

    Motion &motion = registry.motions.get(player);
    Player* player_data = registry.players.has(player) ? &registry.players.get(player) : nullptr;

    if (registry.deathTimers.has(player))
        return;

    // Update player angle to always face the mouse pointer
    vec2 mouse_pos = input_system->get_mouse_position();
    vec2 player_to_mouse = mouse_pos - motion.position;
    float distance_squared = player_to_mouse.x * player_to_mouse.x + player_to_mouse.y * player_to_mouse.y;
    if (distance_squared > 0.001f)
    {
        motion.angle = atan2f(player_to_mouse.y, player_to_mouse.x);
    }

    // Get movement input from input system
    auto key_states = input_system->get_movement_keys();
    vec2 input_vel_dir = {0.f, 0.f}; // velocity input for direction only

    if (key_states.right)
        input_vel_dir += vec2(1.f, 0.f);
    if (key_states.left)
        input_vel_dir += vec2(-1.f, 0.f);
    if (key_states.up)
        input_vel_dir += vec2(0.f, -1.f);
    if (key_states.down)
        input_vel_dir += vec2(0.f, 1.f);

    float magnitude = length(input_vel_dir);
    float elapsed_sec = elapsed_ms / 1000.f;
    auto is_within_radius = [&](const vec2& position, float radius) -> bool {
        for (size_t i = 0; i < registry.blackHoles.components.size(); ++i) {
            Entity hole = registry.blackHoles.entities[i];
            if (!registry.motions.has(hole))
                continue;
            const Motion& hole_motion = registry.motions.get(hole);
            const BlackHole& hole_comp = registry.blackHoles.components[i];
            if (glm::distance(position, hole_motion.position) <= radius)
                return true;
        }
        return false;
    };
    bool player_near_black_hole = !debugging.in_freeze_mode &&
        is_within_radius(motion.position, GameConfig::BLACK_HOLE_DRIFT_RADIUS);
    if (magnitude > 0.f)
        input_vel_dir /= magnitude; // normalize

    // Handle Drift Mode
    if (key_states.space) {
        // Enter Drift Mode
        if (!registry.driftings.has(player)) {
            Drifting& drift = registry.driftings.emplace(player);
            drift.original_drag = motion.drag_coef;
            motion.drag_coef = PLAYER_DRAG_COEF_ADVANCED; // Low drifting drag
        }
        if (player_data && registry.particleEmitters.has(player_data->drift_emitter)) {
            registry.particleEmitters.get(player_data->drift_emitter).enabled = true;
        }

        // Apply acceleration
        if (magnitude > 0.f) {
            motion.velocity += input_vel_dir * PLAYER_DRIFT_ACCELERATION * elapsed_sec;
        }
        
        // Apply drag
        apply_drag(motion, elapsed_ms);
    } 
    else {
        // Exit Drift Mode
        if (registry.driftings.has(player)) {
            Drifting& drift = registry.driftings.get(player);
            motion.drag_coef = drift.original_drag;
            registry.driftings.remove(player);
        }
        if (player_data && registry.particleEmitters.has(player_data->drift_emitter)) {
            registry.particleEmitters.get(player_data->drift_emitter).enabled = false;
        }

        // Basic Movement Logic
        if (magnitude > 0.f)
        {
            if (player_near_black_hole) {
                motion.velocity += input_vel_dir * PLAYER_DRIFT_ACCELERATION * elapsed_sec;
                float speed = length(motion.velocity);
                if (speed > PLAYER_BLACK_HOLE_ESCAPE_SPEED && speed > 0.f) {
                    motion.velocity = (motion.velocity / speed) * PLAYER_BLACK_HOLE_ESCAPE_SPEED;
                }
            } else {
                motion.velocity = input_vel_dir * PLAYER_MOVE_SPEED;
            }
        }
        else
        {
            // Apply drag when no input
            if (player_near_black_hole) {
                float original_drag = motion.drag_coef;
                motion.drag_coef = PLAYER_DRAG_COEF_ADVANCED;
                apply_drag(motion, elapsed_ms);
                motion.drag_coef = original_drag;
            } else {
                apply_drag(motion, elapsed_ms);
            }
        }
    }

    // Enforce boundary constraints
    enforce_boundaries(motion, elapsed_ms, window_width_px, window_height_px);
}

void MovementSystem::update_enemies_movement(float elapsed_ms)
{
    float elapsed_sec = elapsed_ms / 1000.f;

    for (uint i = 0; i < registry.curveMotions.components.size(); i++)
    {
        CurveMotion& curve_motion = registry.curveMotions.components[i];
        Entity entity = registry.curveMotions.entities[i];

        if (!registry.motions.has(entity))
            continue;

        Motion& motion = registry.motions.get(entity);

        if (registry.aiComponents.has(entity))
        {
            const float base_speed = motion.absolute_velocity;

            AIComponent& ai = registry.aiComponents.get(entity);

            // --- Handle state transition to ATTACK ---
            if (ai.intent != ai.last_intent && ai.intent == AIIntent::ATTACK && registry.curveMotions.has(entity))
            {
                CurveMotion& curve = registry.curveMotions.get(entity);

                // Initialize curve motion parameters
                curve.angle = M_PI / 2.f;
                curve.direction = (uniform_dist(*rng) < PROB_TURNS_RIGHT) ? 1 : 2;

                // Initialize previous velocity
                motion.prev_velocity = { 0.f, base_speed };
                motion.velocity = motion.prev_velocity;
            }

            vec2 next_velocity = { 0.f, 0.f };

            // --- Determine movement based on AI intent ---
            switch (ai.intent)
            {
            case AIIntent::CHASE:

            {      // Directly charge towards player
                vec2 diff = ai.target_position - motion.position;
                float dist = length(diff);
                if (dist < 5.f)
                    next_velocity = vec2(0.f);
                else
                    next_velocity = normalize(diff) * (base_speed * 1.2f);


                break;
               
            }

            case AIIntent::RETREAT:
            {
                // Move away from player (target position)
                vec2 dir = normalize(motion.position - ai.target_position);
                next_velocity = dir * base_speed*1.2f;
                break;

            }

            case AIIntent::DODGE:
            {
                // Move sideways (perpendicular to player direction)
                vec2 dir =normalize(ai.target_position - motion.position);
                float dodge_x = dir.x;

             
                if (fabs(dodge_x) < 0.2f)
                    dodge_x = (dodge_x >= 0.f ? 0.2f : -0.2f);
                vec2 dodge_dir = normalize(vec2(dodge_x, 0.f));
                next_velocity = dodge_dir * (base_speed * 1.5f);

                break;
            }

            case AIIntent::ATTACK:
            {
             

                // Curve-based movement
                if (registry.curveMotions.has(entity))
                {
                    CurveMotion& curve = registry.curveMotions.get(entity);
                    const float angular_velocity = base_speed / std::max(1e-6f, curve.radius);
                    curve.angle += angular_velocity * elapsed_sec;
                    // radius is in U(LOWEST_CURVE_MOTION_RADIUS, HIGHEST_CURVE_MOTION_RADIUS)
                    curve.radius = uniform_dist(*rng) * (HIGHEST_CURVE_MOTION_RADIUS - LOWEST_CURVE_MOTION_RADIUS) + LOWEST_CURVE_MOTION_RADIUS;

                    // Assign random direction if not yet set
                    if (curve.direction == 0)
                        curve.direction = (uniform_dist(*rng) < PROB_TURNS_RIGHT) ? 1 : 2;

                    // Compute curved velocity (left/right)
                    if (curve.direction == 1)
                        next_velocity = {
                            -curve.radius * angular_velocity * sin(curve.angle),
                             curve.radius * angular_velocity * cos(curve.angle)
                    };
                    else
                        next_velocity = {
                             curve.radius * angular_velocity * sin(curve.angle),
                             curve.radius * angular_velocity * cos(curve.angle)
                    };
                }
				break;
            }

            default:
            {
                // Idle or undefined state
                next_velocity = vec2(0.f,50);
                break;
            }
            }

            // --- Smooth interpolation between previous and next velocity ---
            motion.velocity = hermite_interpolation(
                motion.prev_velocity.x, motion.prev_velocity.y,
                next_velocity.x, next_velocity.y, elapsed_sec);
       /*     printf("Enemy Velocity: (%.2f, %.2f)\n", motion.velocity.x, motion.velocity.y);*/

            // Update previous velocity for next frame
            motion.prev_velocity = motion.velocity;
        }
    }

    // BOSS move left and right on the top of the screen
    for (Entity e : registry.bosses.entities) {
        if (!registry.bosses.has(e) || !registry.motions.has(e) || registry.deathTimers.has(e))
            continue;

        Motion& m = registry.motions.get(e);
        Boss& boss = registry.bosses.get(e);

        if (boss.state == BossState::ENTERING) {
            // Move down
            m.velocity.x = 0.f;
            m.velocity.y = 100.f; // Entering speed

            // Check if reached target position
            if (m.position.y >= GameConfig::BOSS_Y_POSITION) {
                m.position.y = GameConfig::BOSS_Y_POSITION;
                m.velocity.y = 0.f;
                m.velocity.x = GameConfig::BOSS_SPEED_X; // Start moving sideways
                boss.state = BossState::FIGHTING;
            }
        }
        else {
            // FIGHTING state
            
            // Soft lock Y position
            // Apply a restoring force/velocity towards BOSS_Y_POSITION
            float target_y = GameConfig::BOSS_Y_POSITION;
            float diff_y = target_y - m.position.y;
            
            // Spring-damper system parameters
            float spring_k = 10.0f; 
            float damping_c = 5.0f;
            
            float accel_y = (diff_y * spring_k) - (m.velocity.y * damping_c);
            m.velocity.y += accel_y * elapsed_sec;

            const float left_bound = SCREEN_BOUNDARY_MARGIN + GameConfig::BOSS_BOUND_MARGIN + abs(m.scale.x);
            const float right_bound = window_width_px
                - (SCREEN_BOUNDARY_MARGIN + GameConfig::BOSS_BOUND_MARGIN + abs(m.scale.x));

            if (m.position.x < left_bound) {
                m.position.x = left_bound;
                m.velocity.x = std::abs(m.velocity.x);    
            }
            else if (m.position.x > right_bound) {
                m.position.x = right_bound;
                m.velocity.x = -std::abs(m.velocity.x); 
            }
        }

        m.angle = 0.f;
    }
    for (Entity e : registry.bossmodules.entities) {
        if (!registry.bossmodules.has(e) || !registry.motions.has(e) || registry.deathTimers.has(e))
            continue;
        if (!registry.attaches.has(e))
            continue;

        Attach& module = registry.attaches.get(e);

  
        Entity player = registry.players.entities[0];
        if (!registry.motions.has(player))
            continue;
        BossModule& bm = registry.bossmodules.get(e);
        if (bm.type != BossModuleType::Turret)
            continue;
        if (!registry.motions.has(module.parent) || registry.deathTimers.has(module.parent)) {
            continue;
        }
        Motion& player_motion = registry.motions.get(player);
        Motion& boss_motion = registry.motions.get(module.parent);

        vec2 dir_to_player = player_motion.position - boss_motion.position;

       
        float angle_to_player = atan2f(dir_to_player.y, dir_to_player.x) - M_PI / 2;

       
        module.local_angle = angle_to_player ;
    
    }
}

       



void MovementSystem::apply_drag(Motion &motion, float elapsed_ms)
{
    float elapsed_sec = elapsed_ms / 1000.f;
    if (motion.drag_coef > 0.f && elapsed_sec > 0.f)
    { // validate to be positive
        float speed = length(motion.velocity);
        if (speed > 0.f)
        {
            float drag_factor = std::max(0.f, 1.f - motion.drag_coef * elapsed_sec);
            motion.velocity *= drag_factor;
            if (length(motion.velocity) < 1.f) // threshold to zero
                motion.velocity -= motion.velocity;
        }
    }
}

void MovementSystem::enforce_boundaries(Motion &motion, float elapsed_ms,
                                        float window_width, float window_height)
{
    float half_width = abs(motion.scale.x) * 0.5f;
    float half_height = abs(motion.scale.y) * 0.5f;

    // Player boundary (considering player size)
    float min_x = SCREEN_BOUNDARY_MARGIN + half_width;
    float max_x = window_width - SCREEN_BOUNDARY_MARGIN - half_width;
    float min_y = SCREEN_BOUNDARY_MARGIN + half_height;
    float max_y = window_height - SCREEN_BOUNDARY_MARGIN - half_height;

    // Predict next position based on current velocity
    float step_seconds = elapsed_ms / 1000.f;
    float next_x = motion.position.x + motion.velocity.x * step_seconds;
    float next_y = motion.position.y + motion.velocity.y * step_seconds;

    // If moving out of bounds, stop movement in that direction
    if (next_x < min_x)
    {
        motion.position.x = min_x;
        motion.velocity.x = 0.f;
    }
    else if (next_x > max_x)
    {
        motion.position.x = max_x;
        motion.velocity.x = 0.f;
    }

    if (next_y < min_y)
    {
        motion.position.y = min_y;
        motion.velocity.y = 0.f;
    }
    else if (next_y > max_y)
    {
        motion.position.y = max_y;
        motion.velocity.y = 0.f;
    }
}

// Hermite helper
inline vec2 MovementSystem::hermite_interpolation(float x0, float y0, float x1, float y1, float delta_t)
{

    float normalized_t = glm::clamp(delta_t * 40.f, 0.f, 1.f);
    float s = normalized_t * normalized_t * (3.f - 2.f * normalized_t);

 
    float s0 = sqrt(x0 * x0 + y0 * y0);
    float s1 = sqrt(x1 * x1 + y1 * y1);
    float sp = (1.f - s) * s0 + s * s1;

    float a0 = std::atan2(y0, x0);
    float a1 = std::atan2(y1, x1);
    float d = std::atan2(std::sin(a1 - a0), std::cos(a1 - a0));
    float a = a0 + s * d;

    return sp * glm::vec2(std::cos(a), std::sin(a));
}

