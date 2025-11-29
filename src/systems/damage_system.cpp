#include "damage_system.hpp"
#include "audio_system.hpp"
#include "score_system.hpp"
#include "tiny_ecs_registry.hpp"
#include "components.hpp"
#include "game_config.hpp"
#include <iostream>
#include "render_system.hpp"
#include "world_init.hpp" 
#include "tutorial_system.hpp"

using namespace GameConfig;

DamageSystem::DamageSystem(std::default_random_engine* rng)
	: rng(rng)
	, uniform_dist(0.f, 1.f) {
}

DamageSystem::~DamageSystem() = default;

float DamageSystem::calc_incident_angle(Entity shell_entity, vec2 collision_normal)
{
	if (!registry.motions.has(shell_entity)) {
		return -1.0f; // Invalid angle
	}
	
	const Motion& shell_motion = registry.motions.get(shell_entity);
	
	// Ensure collision normal is valid and normalized
	const float normal_length_sq = glm::dot(collision_normal, collision_normal);
	if (normal_length_sq < 0.0001f) {
		return -1.0f; // Invalid normal
	}
	
	const float velocity_length_sq = glm::dot(shell_motion.velocity, shell_motion.velocity);
	if (velocity_length_sq < 0.00000001f) {
		return -1.0f; // Zero velocity
	}
	
	// Normalize collision normal if needed
	const vec2 normal_normalized = (normal_length_sq >= 0.99f && normal_length_sq <= 1.01f)
		? collision_normal
		: collision_normal * glm::inversesqrt(normal_length_sq);
	
	// Calculate incident angle: θ = arccos(|v·n| / |v|)
	const vec2 velocity_dir = shell_motion.velocity * glm::inversesqrt(velocity_length_sq);
	const float cos_incident_angle = glm::abs(glm::dot(velocity_dir, normal_normalized));
	const float incident_angle_deg = acos(glm::clamp(cos_incident_angle, 0.0f, 1.0f)) * (180.0f / M_PI);
	
	return incident_angle_deg;
}

// Helper function to handle shell ricochet logic
bool DamageSystem::handle_ricochet(Entity shell_entity, Entity armored_entity, 
                                       vec2 collision_normal, int colliding_edge_index, float incident_angle_deg)
{
	if (!registry.shells.has(shell_entity) || !registry.armors.has(armored_entity)) {
		return false;
	}
	
	Shell& shell = registry.shells.get(shell_entity);
	
	// Check if this shell can ricochet
	if (!shell.can_ricochet || incident_angle_deg < 0.0f) {
		return false;
	}
	
	Motion& shell_motion = registry.motions.get(shell_entity);
	
	// Normalize collision normal once (avoid redundant normalization later)
	const float normal_length_sq = glm::dot(collision_normal, collision_normal);
	const vec2 normalized_normal = (normal_length_sq >= 0.99f && normal_length_sq <= 1.01f) 
		? collision_normal 
		: glm::normalize(collision_normal);
	
	// Calculate dot product once for both checks
	const float dot_vel_normal = glm::dot(shell_motion.velocity, normalized_normal);
	
	// Check if this is the same edge and shell is moving away
	if (shell.last_ricochet_entity == armored_entity && 
	    shell.last_ricochet_edge_index == colliding_edge_index &&
	    colliding_edge_index != -1 &&
	    dot_vel_normal >= 0.0f) {
		return true; // Skip - moving away from edge surface
	}
	
	// Ricochet if incident angle is greater than the threshold AND shell is moving towards surface
	if (incident_angle_deg > shell.ricochet_angle_deg && dot_vel_normal < 0.0f) {
		// Reflect the velocity: v' = v - 2(v·n)n
		shell_motion.velocity -= 2.0f * dot_vel_normal * normalized_normal;
		
		// Update shell angle to match new velocity direction
		shell_motion.angle = atan2f(shell_motion.velocity.y, shell_motion.velocity.x);
		
		// Restore shell to previous position (before collision occurred)
		shell_motion.position = shell_motion.prev_position;
		
		// Reduce penetration after ricochet
		shell.penetration *= shell.ricochet_pen_factor;
		
		// Store ricochet information to prevent immediate re-collision
		shell.last_ricochet_entity = armored_entity;
		shell.last_ricochet_edge_index = colliding_edge_index;

		if (tutorial_system != nullptr && registry.shells.has(shell_entity)) {
			const Shell& shell_data = registry.shells.get(shell_entity);
			if (registry.players.has(shell_data.owner)) {
				tutorial_system->onRicochet();
			}
		}
		
		return true; // Ricochet!
	}

	return false; // No ricochet
}

bool DamageSystem::is_penetrated(Entity shell_entity, Entity target_entity, float incident_angle_deg)
{
	if (!registry.shells.has(shell_entity)) {
		return false;
	}
	
	const Shell& shell = registry.shells.get(shell_entity);
	
	// Get armor thickness if target has armor
	if (!registry.armors.has(target_entity)) {
		return true; // No armor -> always penetrate
	}
	
	const float armor_thickness = registry.armors.get(target_entity).thickness;
	if (armor_thickness <= 0.0f) {
		return true; // 0 armor
	}
	
	// Invalid angle -> assume perpendicular hit
	if (incident_angle_deg < 0.0f) {
		return shell.penetration > armor_thickness;
	}
	
	// Calculate effective armor: Ea = a / cos(θ)
	// Clamp cos to avoid division by very small values
	const float incident_angle_rad = incident_angle_deg * (M_PI / 180.0f);
	const float cos_theta = glm::max(cosf(incident_angle_rad), 0.01f);
	const float effective_armor = armor_thickness / cos_theta;
	
	return shell.penetration > effective_armor;
}

float DamageSystem::calc_shell_damage(const Shell& shell, bool penetrated)
{
	// Calculate base damage based on penetration and shell type
	float effective_dmg_base = shell.dmg_base;
	
	if (!penetrated) {
		// Not penetrated
		if (shell.type == ShellType::HE) {
			// HE shells do reduced damage even if not penetrated
			effective_dmg_base *= HE_NON_PENETRATION_DAMAGE_RATIO;
		} else {
			// AP and Bullet shells do 0 damage if not penetrated
			effective_dmg_base = 0.0f;
		}
	}
	
	// Apply random damage bonus
	float damage_multiplier = 1.0f + uniform_dist(*rng) * shell.dmg_bonus_range;
	
	return effective_dmg_base * damage_multiplier;
}
void DamageSystem::spawn_enemy_hit_particles(Entity target_entity, const vec2& hit_position, const vec2& bullet_velocity)
{
	if (renderer == nullptr)
		return;
	if (!registry.enemies.has(target_entity))
		return;
	if (!registry.motions.has(target_entity))
		return;

	vec2 emission_dir = bullet_velocity;
	float speed_sq = glm::dot(emission_dir, emission_dir);
	if (speed_sq > 0.0001f) {
		emission_dir = -emission_dir * glm::inversesqrt(speed_sq);
		float bias_deg = GameConfig::ENEMY_DAMAGE_PARTICLE_BIAS_DEG;
		if (bias_deg > 0.f && rng != nullptr) {
			float bias_sign = (uniform_dist(*rng) > 0.5f) ? 1.f : -1.f;
			constexpr float DEG2RAD = 3.14159265358979323846f / 180.f;
			float rad = bias_sign * bias_deg * DEG2RAD;
			float c = cosf(rad);
			float s = sinf(rad);
			emission_dir = vec2(
				emission_dir.x * c - emission_dir.y * s,
				emission_dir.x * s + emission_dir.y * c);
		}
	}
	else {
		emission_dir = vec2(-1.f, 0.f);
	}

	const Motion& target_motion = registry.motions.get(target_entity);
	vec2 local_offset = { 0.f, 0.f };
	vec2 world_offset = hit_position - target_motion.position;
	float cos_angle = cosf(-target_motion.angle);
	float sin_angle = sinf(-target_motion.angle);
	local_offset.x = world_offset.x * cos_angle - world_offset.y * sin_angle;
	local_offset.y = world_offset.x * sin_angle + world_offset.y * cos_angle;
	if (target_motion.scale.x < 0.f) {
		local_offset.x = -local_offset.x;
	}

	Entity emitter = createParticleEmitter(renderer, target_entity, ParticleEmitterPreset::EnemyDamageBurst, local_offset);
	if (!registry.particleEmitters.has(emitter))
		return;

	ParticleEmitter& emitter_comp = registry.particleEmitters.get(emitter);
	emitter_comp.owner = target_entity;
	emitter_comp.local_offset = local_offset;
	emitter_comp.enabled = false;
	emitter_comp.align_to_owner_angle = false;
	emitter_comp.align_to_owner_velocity = false;
	emitter_comp.base_direction = emission_dir;
	emitter_comp.auto_destroy_when_empty = true;
	emitter_comp.emission_accumulator += GameConfig::ENEMY_DAMAGE_PARTICLE_BURST;

	Entity mirror_entity = createParticleEmitter(renderer, target_entity, ParticleEmitterPreset::EnemyDamageBurst, local_offset);
	if (registry.particleEmitters.has(mirror_entity)) {
		ParticleEmitter& mirror_comp = registry.particleEmitters.get(mirror_entity);
		mirror_comp = emitter_comp;
		mirror_comp.base_direction = -emission_dir;
		mirror_comp.auto_destroy_when_empty = true;
		mirror_comp.emission_accumulator = GameConfig::ENEMY_DAMAGE_PARTICLE_BURST * 0.4f;

		if (registry.motions.has(mirror_entity)) {
			registry.motions.get(mirror_entity).position = hit_position;
		}
		if (registry.attaches.has(mirror_entity)) {
			registry.attaches.get(mirror_entity).on_parent_missing = Attach::OnParentMissing::DetachKeepWorld;
		}
	}

	if (registry.motions.has(emitter)) {
		registry.motions.get(emitter).position = hit_position;
	}
	if (registry.attaches.has(emitter)) {
		registry.attaches.get(emitter).on_parent_missing = Attach::OnParentMissing::DetachKeepWorld;
	}
}

void DamageSystem::handle_damage_collisions(AudioSystem* audio_system, ScoreSystem* score_system)
{
	
	auto& collisionsRegistry = registry.collisions;
	for (uint i = 0; i < collisionsRegistry.components.size(); i++) {
		Entity entity = collisionsRegistry.entities[i];
		Entity entity_other = collisionsRegistry.components[i].other;
		Collision& collision = collisionsRegistry.components[i];

		// Determine which is shell and which is target
		Entity shell_entity = Entity();
		Entity target_entity = Entity();
		vec2 collision_normal = vec2(0);
		int colliding_edge_index = -1;
		
		if (registry.shells.has(entity) && registry.survivables.has(entity_other)) {
			shell_entity = entity;
			target_entity = entity_other;
			collision_normal = collision.collision_normals.second;
			colliding_edge_index = collision.edge_index_other;
		}
		else if (registry.survivables.has(entity) && registry.shells.has(entity_other)) {
			shell_entity = entity_other;
			target_entity = entity;
			collision_normal = collision.collision_normals.first;
			colliding_edge_index = collision.edge_index_entity;
		}
		else if ((registry.deadlys.has(entity) && registry.players.has(entity_other)) ||
		         (registry.players.has(entity) && registry.deadlys.has(entity_other))) {
			// Deadly collision with player
			Entity player = registry.players.has(entity) ? entity : entity_other;
			Entity deadly_entity = registry.deadlys.has(entity) ? entity : entity_other;
			// Check if the deadly entity is an enemy
			if (registry.enemies.has(deadly_entity)) {
				Enemy& enemy = registry.enemies.get(deadly_entity);

				// Only apply damage if player is still alive
				if (registry.survivables.has(player)) {
					// Invincible check
					Invincible& inv = registry.invincibles.has(player)
						? registry.invincibles.get(player)
						: registry.invincibles.emplace(player);

					if (inv.enabled) {
						// If player is invincible, skip damage
						continue;
					}
					
					Survivable& player_surv = registry.survivables.get(player);
					
					// Apply damage based on enemy's impact_damage
					player_surv.health -= (int)enemy.impact_damage;
					
					// Activate invincibility frames
					{
						Invincible& inv_frames = registry.invincibles.has(player)
							? registry.invincibles.get(player)
							: registry.invincibles.emplace(player);
						inv_frames.enabled = true;
						inv_frames.timer_ms = inv_frames.duration_ms;
					}

					// Player death check
					if (player_surv.health <= 0) {
						handle_entity_death(player, audio_system, score_system);
					}
					else {
						// Optional: play collision damage sound / feedback when not dead
						if (audio_system != nullptr)
							audio_system->play_sound("collision_damage");
					}
				}
			}
		
			continue;
		}
		else if ((registry.deadlys.has(entity) && registry.shields.has(entity_other)) ||
			(registry.shields.has(entity) && registry.deadlys.has(entity_other))) {

			Entity shield_entity = registry.shields.has(entity) ? entity : entity_other;
			Entity deadly_entity = registry.deadlys.has(entity) ? entity : entity_other;

			if (!registry.survivables.has(shield_entity) ||
				!registry.survivables.has(deadly_entity) ||
				!registry.enemies.has(deadly_entity)) {
				continue;
			}

			Survivable& shield_surv = registry.survivables.get(shield_entity);
			Survivable& enemy_surv = registry.survivables.get(deadly_entity);
			Enemy& enemy = registry.enemies.get(deadly_entity);

			if (enemy.type == EnemyType::CRUISER ||
				enemy.type == EnemyType::HELLDOG ||
				enemy.type == EnemyType::BOSS ||
				enemy.type == EnemyType::BOSS_MODULE) {

				int dmg = (int)glm::max(0.f, shield_surv.health);

				if (dmg > 0) {
					enemy_surv.health -= dmg;

					Shield& shield_comp = registry.shields.get(shield_entity);
					if (registry.players.has(shield_comp.owner)) {
						Entity dmg_event_entity;
						DamageEvent& damage_event = registry.damageEvents.emplace(dmg_event_entity);
						if (registry.motions.has(deadly_entity)) {
							damage_event.position = registry.motions.get(deadly_entity).position;
						}
						damage_event.amount = dmg;
					}
					bool prevent_death_in_tutorial = tutorial_system != nullptr &&
						tutorial_system->shouldPreventEnemyDeath(deadly_entity, enemy_surv);

					if (enemy_surv.health <= 0 && !prevent_death_in_tutorial) {
						handle_entity_death(deadly_entity, audio_system, score_system);
					}

					if (audio_system != nullptr) {
						audio_system->play_sound("collision_damage");
					}
				}
				if (audio_system != nullptr) {
					audio_system->play_sound("shield_break");
				}
				registry.remove_all_components_of(shield_entity);
			}

			continue; 
		}
		else {
			
			continue; // No relevant collision
		}
		
		
		// Handle shell collision
		Shell& shell = registry.shells.get(shell_entity);
		
		// Skip if shell is hitting its owner
		if (shell.owner == target_entity) {
			continue;
		}

		// player deos not shot their shields
		if (registry.shields.has(target_entity)) {
			Shield& shield = registry.shields.get(target_entity);
			if (shield.owner == shell.owner) {
				continue;
			}
		}

		// BOSS's module only hit player (no self hitting)
		if (registry.enemies.has(shell.owner) && registry.enemies.get(shell.owner).type == EnemyType::BOSS_MODULE) {
			if (!registry.players.has(target_entity) && !registry.shields.has(target_entity)) {
				if (registry.motions.has(shell_entity)) {
					Motion& sm = registry.motions.get(shell_entity);
				}
				continue; 
			}
		}
		
		// Clear last ricochet state if colliding with a different entity
		if (shell.last_ricochet_entity != target_entity) {
			shell.last_ricochet_entity = Entity();
			shell.last_ricochet_edge_index = -1;
		}
		
		float incident_angle_deg = calc_incident_angle(shell_entity, collision_normal);
		vec2 hit_position = { 0.f, 0.f };
		vec2 bullet_velocity = { 0.f, 0.f };
		if (registry.motions.has(shell_entity)) {
			const Motion& shell_motion = registry.motions.get(shell_entity);
			hit_position = shell_motion.position;
			vec2 candidate = shell_motion.prev_velocity;
			if (glm::dot(candidate, candidate) < 0.0001f) {
				candidate = shell_motion.velocity;
			}
			bullet_velocity = candidate;
		}
		else if (registry.motions.has(target_entity)) {
			hit_position = registry.motions.get(target_entity).position;
		}
		
		// Try ricochet if target has armor
		if (handle_ricochet(shell_entity, target_entity, collision_normal, colliding_edge_index, incident_angle_deg)) {
			// Play ricochet sound effect
			if (audio_system != nullptr)
				audio_system->play_sound("ricochet");

			continue; // Ricochet!
		}
		
		bool penetrated = is_penetrated(shell_entity, target_entity, incident_angle_deg);
		float damage = calc_shell_damage(shell, penetrated);

		if (tutorial_system != nullptr) {
			tutorial_system->onShellDamage(target_entity, shell, penetrated, damage);
		}

		// handle Boss damage
		if (damage > 0.0f && registry.enemies.has(target_entity) && registry.enemies.get(target_entity).type == EnemyType::BOSS)
		 {
			// hit Boss main body
			int dmg_boss = (int)(damage * GameConfig::DMG_TO_BOSS_WHEN_HIT_BOSS);
			if (dmg_boss > 0 && registry.survivables.has(target_entity)) {
				Survivable& s = registry.survivables.get(target_entity);
				s.health -= dmg_boss;
				if (registry.players.has(shell.owner)) { 
					Entity event; 
					DamageEvent& dmg_event = registry.damageEvents.emplace(event); 
					if (registry.motions.has(target_entity)) {
						dmg_event.position = registry.motions.get(target_entity).position;
						dmg_event.amount = dmg_boss;
					}
				}
				if (s.health <= 0) {
					handle_entity_death(target_entity, audio_system, score_system);
					}
					else {
						spawn_enemy_hit_particles(target_entity, hit_position, bullet_velocity);
						if (audio_system) audio_system->play_sound("hit_shell");
					}
			}
			else {
				if (audio_system) audio_system->play_sound("block_shell", 1.2f);
			}
			registry.remove_all_components_of(shell_entity);
			continue; 
		}

		if (damage > 0.0f && registry.enemies.has(target_entity) && 
			registry.enemies.get(target_entity).type == EnemyType::BOSS_MODULE &&
			registry.bossmodules.has(target_entity)) {
			// hit Boss's module
			const BossModule& bm = registry.bossmodules.get(target_entity);
			bool module_died_now = false;
			
			if (registry.bossMainGuns.has(target_entity)) {
				goto SKIP_BOSS_MODULE_DAMAGE;
			}

			// BOSS's module get 100% hurt
			int dmg_module = (int)(damage * GameConfig::DMG_TO_MODULE_WHEN_HIT_MODULE);
			if (dmg_module > 0 && registry.survivables.has(target_entity)) {
				Survivable& ms = registry.survivables.get(target_entity);
				ms.health -= dmg_module;
				if (registry.players.has(shell.owner)) {
					Entity event;
					DamageEvent& dmg_event = registry.damageEvents.emplace(event);
					if (registry.motions.has(target_entity)) { 
						dmg_event.position = registry.motions.get(target_entity).position; 
						dmg_event.amount = dmg_module; 
					}
				}
				if (ms.health <= 0) {
					handle_entity_death(target_entity, audio_system, score_system);
					module_died_now = true;
					}else {
						spawn_enemy_hit_particles(target_entity, hit_position, bullet_velocity);
						if (audio_system) audio_system->play_sound("hit_shell");
					}
			}

SKIP_BOSS_MODULE_DAMAGE:
			// BOSS's main body get dmg_forward_ratio% hurt
			if (bm.boss && registry.survivables.has(bm.boss)) {
				int dmg_boss = (int)(damage * glm::max(0.f, bm.dmg_forward_ratio));
				if (dmg_boss > 0) {
					Survivable& bs = registry.survivables.get(bm.boss);
					bs.health -= dmg_boss;
					if (registry.players.has(shell.owner)) { 
						Entity event; 
						DamageEvent& dmg_event = registry.damageEvents.emplace(event); 
						if (registry.motions.has(bm.boss)) { 
							dmg_event.position = registry.motions.get(bm.boss).position; 
							dmg_event.amount = dmg_boss;
						}
					}
					if (bs.health <= 0) {
						handle_entity_death(bm.boss, audio_system, score_system);
					}
					else {
						spawn_enemy_hit_particles(bm.boss, hit_position, bullet_velocity);
						if (audio_system && !module_died_now) audio_system->play_sound("hit_shell");
					}
				}
			}
			registry.remove_all_components_of(shell_entity);
			continue; 
		}

		// Apply damage
		if (damage > 0.0f) {
		
			if (registry.players.has(target_entity)) {
				Invincible& inv = registry.invincibles.has(target_entity)
					? registry.invincibles.get(target_entity)
					: registry.invincibles.emplace(target_entity);

				if (inv.enabled) {
					registry.remove_all_components_of(shell_entity); // Optional: remove shell even if no damage
					continue;
				}
				inv.enabled = true;
				inv.timer_ms = inv.duration_ms;
			}
			Survivable& survivable = registry.survivables.get(target_entity);
			survivable.health -= (int)damage;
			bool prevent_death_in_tutorial = tutorial_system != nullptr &&
				tutorial_system->shouldPreventEnemyDeath(target_entity, survivable);

			// Display DamageEvent when player damages enemy
			if (registry.players.has(shell.owner) && registry.deadlys.has(target_entity)) {
					Entity damage_event_entity;
					DamageEvent& damage_event = registry.damageEvents.emplace(damage_event_entity);
					if (registry.motions.has(target_entity)) damage_event.position = registry.motions.get(target_entity).position;
					damage_event.amount = (int)damage;
				}
			// Check if entity died
			if (survivable.health <= 0 && !prevent_death_in_tutorial) {
				if (registry.shields.has(target_entity)) {
					if (audio_system != nullptr) {
						audio_system->play_sound("shield_break");
					}
					registry.remove_all_components_of(target_entity);
				} else {
					handle_entity_death(target_entity, audio_system, score_system);
				}
			}
			else {
				if (registry.enemies.has(target_entity)) {
					spawn_enemy_hit_particles(target_entity, hit_position, bullet_velocity);
				}
				// Optional: play hit by shell sound / feedback when not dead
				if (audio_system != nullptr)
					audio_system->play_sound("hit_shell");

				if (!registry.hitFlashes.has(target_entity))
					registry.hitFlashes.emplace(target_entity);
				else
					registry.hitFlashes.get(target_entity).timer_ms = 0.f;
			}
		} else {
			// Optional: play no damage hit sound / feedback
			if (audio_system != nullptr)
				audio_system->play_sound("block_shell", 1.2f);
		}
		
		// Remove the shell
		registry.remove_all_components_of(shell_entity);
	}
}

void DamageSystem::apply_direct_damage(Entity target, int amount, AudioSystem* audio_system, ScoreSystem* score_system)
{
	if (amount <= 0 || !registry.survivables.has(target))
		return;

	if (registry.players.has(target)) {
		Invincible& inv = registry.invincibles.has(target)
			? registry.invincibles.get(target)
			: registry.invincibles.emplace(target);
		if (inv.enabled)
			return;
		inv.enabled = true;
		inv.timer_ms = inv.duration_ms;
	}

	Survivable& surv = registry.survivables.get(target);
	surv.health -= amount;

	Entity dmg_event_entity;
	DamageEvent& dmg_event = registry.damageEvents.emplace(dmg_event_entity);
	if (registry.motions.has(target)) {
		dmg_event.position = registry.motions.get(target).position;
	}
	dmg_event.amount = amount;

	bool prevent_death_in_tutorial = tutorial_system != nullptr &&
		tutorial_system->shouldPreventEnemyDeath(target, surv);

	if (surv.health <= 0 && !prevent_death_in_tutorial) {
		handle_entity_death(target, audio_system, score_system);
	}
	else {
		if (audio_system)
			audio_system->play_sound("hit_shell");

		if (!registry.hitFlashes.has(target))
			registry.hitFlashes.emplace(target);
		else
			registry.hitFlashes.get(target).timer_ms = 0.f;
	}
}

void DamageSystem::handle_entity_death(Entity entity, AudioSystem* audio_system, ScoreSystem* score_system)
{
	// Player
	if (registry.players.has(entity)) {

		// explose before kill
		vec2 pos = registry.motions.get(entity).position;

		createExplosion_1(renderer, pos);

		kill_player(entity, audio_system);
	}
	// Enemy
	else if (registry.deadlys.has(entity)) {

		// explose before kill
		vec2 pos = registry.motions.get(entity).position;
		
		if (registry.enemies.has(entity)) {
			const Enemy& enemy = registry.enemies.get(entity);

			switch (enemy.type) {
			case EnemyType::HELLDOG:
				createExplosion_1(renderer, pos);
				break;
			case EnemyType::CRUISER:
				createExplosion_2(renderer, pos);
				break;
			case EnemyType::BOSS_MODULE:
				createExplosion_2(renderer, pos);
				break;
			case EnemyType::BOSS:
				createExplosion_3(renderer, pos);
				break;
			default:
				createExplosion_1(renderer, pos);
				break;
			}
		}
		else {
			createExplosion_1(renderer, pos);
		}
	}

		kill_enemy(entity, score_system, audio_system);
	
}

void DamageSystem::kill_player(Entity player, AudioSystem* audio_system)
{
	if (!registry.deathTimers.has(player)) {
		registry.deathTimers.emplace(player);
		registry.lightUps.remove(player); // remove light up on death
		registry.invincibles.remove(player); // remove invincibility on death
		
		if (audio_system != nullptr) {
			audio_system->play_sound("player_death",2.f);
		}
		
		// Player death effects
		if (registry.motions.has(player)) {
			Motion& motion = registry.motions.get(player);
			motion.velocity = { 0.f, PLAYER_DEATH_SINK_SPEED };
		}
		
		// Ensure death color is set (insert if doesn't exist, robustness)
		if (registry.colors.has(player)) {
			registry.colors.get(player) = PLAYER_DEATH_COLOR;
		} else {
			registry.colors.emplace(player, PLAYER_DEATH_COLOR);
		}
		if (registry.players.has(player)) {
			registry.players.get(player).score = 0;
		}
	}
}

void DamageSystem::kill_enemy(Entity enemy, ScoreSystem* score_system, AudioSystem* audio_system)
{
	if (audio_system != nullptr) {
		audio_system->play_sound("enemyDeath");
	}

	bool suppress_score = false;
	if (tutorial_system != nullptr) {
		suppress_score = tutorial_system->onEnemyKilled(enemy);
	}

	unsigned int points = 1; 
	if (registry.enemies.has(enemy)) {
		const Enemy& e = registry.enemies.get(enemy);

		if (!e.award_score_on_death) {
			registry.remove_all_components_of(enemy);
			return;
		}

		switch (e.type) {
		case EnemyType::HELLDOG: points = HELLDOG_SCORE; break;
		case EnemyType::CRUISER: points = CRUISER_SCORE; break;
		case EnemyType::BOSS: points = BOSS_SCORE; break;
		case EnemyType::BOSS_MODULE: points = BOSS_MODULE_SCORE; break;
		default: points = 1; break;
			// }
		}

		registry.remove_all_components_of(enemy);

		if (!suppress_score) {
			if (!registry.players.entities.empty()) {
				Entity player = registry.players.entities[0];
				if (registry.players.has(player)) {
					registry.players.get(player).score += points;
				}
			}
			if (score_system) {
				score_system->add_points(points);
			}
		}
	}
}
