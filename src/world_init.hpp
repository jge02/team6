#pragma once

#include "common.hpp"
#include "tiny_ecs.hpp"
#include "systems/render_system.hpp"

// These are hardcoded to the dimensions of the entity texture
// BB = bounding box
const float FISH_BB_WIDTH  = 0.6f * 165.f;
const float FISH_BB_HEIGHT = 0.6f * 165.f;
const float CRUISER_BB_WIDTH   = 0.6f * 300.f;	// 1001
const float CRUISER_BB_HEIGHT  = 0.6f * 202.f;	// 870

// the player
Entity createPlayer(RenderSystem* renderer, vec2 pos);

// the prey
Entity createPowerUp_Health(RenderSystem* renderer, vec2 position);

// the enemy
Entity createCruiser(RenderSystem* renderer, vec2 position);

Entity createHellDog(RenderSystem* renderer, vec2 position);
// another enemy
Entity createCruiser_1(RenderSystem* renderer, vec2 position);

// a line for debugging purposes
Entity createLine(vec2 position, vec2 size, vec3 color);

// the boss 1
Entity createBoss(RenderSystem* renderer, vec2 pos);

// the boss 2
Entity createBoss2(RenderSystem* renderer, vec2 pos);

// the boss 3
Entity createBoss3(RenderSystem* renderer, vec2 pos);


// AABB rectangle for debugging purposes
void drawAABB(vec2 min_corner, vec2 max_corner, vec3 color);

// a egg
Entity createEgg(vec2 pos, vec2 size);

// Spawn shell at gun point position with the specified owner
Entity createShell(RenderSystem* renderer, vec2 position, vec2 velocity, Entity owner, const Weapon& weapon);

// a gun point attached to player
Entity createGunPoint(vec2 offset);

// a scrolling background
Entity createBackground(RenderSystem* renderer, vec2 position, TEXTURE_ASSET_ID texture, float vertical_speed);

// a flame
Entity createFlame(RenderSystem* renderer, Entity parent);

// generic particle emitter
Entity createParticleEmitter(RenderSystem* renderer, Entity parent, ParticleEmitterPreset preset, vec2 local_offset = { 0.f, 0.f });

// black hole spawner
Entity createBlackHole(RenderSystem* renderer, vec2 position, float strength);

// a explosure effect (small)
Entity createExplosion_1(RenderSystem* renderer, vec2 pos);

// a explosure effect (middle)
Entity createExplosion_2(RenderSystem* renderer, vec2 pos);

// a explosure effect (big)
Entity createExplosion_3(RenderSystem* renderer, vec2 pos);

// a powerUp (shield)
Entity createPowerUp_Shield(RenderSystem* renderer, vec2 position);

// a powerUp (freeze)
Entity createPowerUp_Freeze(RenderSystem* renderer, vec2 position);

// a powerUp (gunpoint)
Entity createPowerUp_GunPoint(RenderSystem* renderer, vec2 position);

// a shield
Entity createShield(RenderSystem* renderer, Entity parent);
