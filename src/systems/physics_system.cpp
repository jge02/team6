// internal
#include "physics_system.hpp"
#include "world_init.hpp"
#include "game_config.hpp"
#include <unordered_map>
#include <cmath>

using namespace GameConfig;

// Transform a 2D point from local space to world space using motion data
vec2 transformPoint2D(const vec2& localPoint, const Motion& motion);

// Spatial hash helper structure
struct SpatialHash {
	std::unordered_map<int64_t, std::vector<Entity>> grid;
	
	// Hash function for 2D grid coordinates
	static int64_t hash_coords(int x, int y) {
		return ((int64_t) x << 32) | ((int64_t) y & 0xFFFFFFFF);
	}
	
	// Get cell coordinates for a position
	static void get_cell(const vec2& pos, int& out_x, int& out_y) {
		out_x = (int) floor(pos.x / SPATIAL_HASH_CELL_SIZE);
		out_y = (int) floor(pos.y / SPATIAL_HASH_CELL_SIZE);
	}
	
	void clear() {
		grid.clear();
	}
	
	// Insert entity into spatial hash based on its mesh vertices (more precise than AABB)
	void insert(Entity entity, const Motion& motion, const MeshBoundingBox& meshBB) {
		int min_x = std::numeric_limits<int>::max();
		int min_y = std::numeric_limits<int>::max();
		int max_x = std::numeric_limits<int>::lowest();
		int max_y = std::numeric_limits<int>::lowest();
		
		// Transform all mesh vertices to world space and find cell bounds
		for (const Edge& edge : meshBB.edges) {
			vec2 v0_world = transformPoint2D(edge.vertices.first, motion);
			vec2 v1_world = transformPoint2D(edge.vertices.second, motion);
			
			int cell_x0, cell_y0, cell_x1, cell_y1;
			get_cell(v0_world, cell_x0, cell_y0);
			get_cell(v1_world, cell_x1, cell_y1);
			
			min_x = std::min(min_x, std::min(cell_x0, cell_x1));
			min_y = std::min(min_y, std::min(cell_y0, cell_y1));
			max_x = std::max(max_x, std::max(cell_x0, cell_x1));
			max_y = std::max(max_y, std::max(cell_y0, cell_y1));
		}
		
		// Insert into all cells that the mesh overlaps
		for (int x = min_x; x <= max_x; ++x) {
			for (int y = min_y; y <= max_y; ++y) {
				int64_t key = hash_coords(x, y);
				grid[key].push_back(entity);
			}
		}
	}
	
	// Query potential collisions for an entity
	void query(const AxisAlignedBoundingBox& aabb, std::vector<Entity>& out_entities) {
		int min_x, min_y, max_x, max_y;
		get_cell(aabb.min, min_x, min_y);
		get_cell(aabb.max, max_x, max_y);
		
		// Check all cells that the AABB overlaps
		for (int x = min_x; x <= max_x; ++x) {
			for (int y = min_y; y <= max_y; ++y) {
				int64_t key = hash_coords(x, y);
				auto it = grid.find(key);
				if (it != grid.end()) {
					for (Entity e : it->second) {
						out_entities.push_back(e);
					}
				}
			}
		}
	}
};

// Get entity mass from its MeshBoundingBox component
// Returns default mass if entity doesn't have a MeshBoundingBox
float get_entity_mass(Entity entity) {
	if (registry.meshBoundingBoxes.has(entity)) {
		return registry.meshBoundingBoxes.get(entity).mass;
	}
	return DFLT_MASS;
}

// Returns the local bounding coordinates scaled by the current size of the entity
vec2 get_bounding_box(const Motion& motion)
{
	// abs is to avoid negative scale due to the facing direction.
	return { abs(motion.scale.x), abs(motion.scale.y) };
}

// Transform a 2D point from local space to world space using motion data
vec2 transformPoint2D(const vec2& localPoint, const Motion& motion)
{
	float cos_angle = cos(motion.angle);
	float sin_angle = sin(motion.angle);
	
	// Apply scale
	vec2 scaled = localPoint * motion.scale;
	
	// Apply rotation
	vec2 rotated = vec2(
		scaled.x * cos_angle - scaled.y * sin_angle,
		scaled.x * sin_angle + scaled.y * cos_angle
	);
	
	// Apply translation
	return rotated + motion.position;
}

// Transform a 2D vector (like a normal) with rotation only
vec2 transformVector2D(const vec2& localVector, const Motion& motion)
{
	float cos_angle = cos(motion.angle);
	float sin_angle = sin(motion.angle);
	
	// Apply rotation only (no scale or translation for normals)
	return vec2(
		localVector.x * cos_angle - localVector.y * sin_angle,
		localVector.x * sin_angle + localVector.y * cos_angle
	);
}

// Check if two 2D line segments intersect
bool segmentsIntersect(const vec2& a1, const vec2& a2, const vec2& b1, const vec2& b2)
{
	vec2 r = a2 - a1;
	vec2 s = b2 - b1;
	vec2 q_p = b1 - a1;
	
	float r_cross_s = r.x * s.y - r.y * s.x;
	float q_p_cross_r = q_p.x * r.y - q_p.y * r.x;
	
	// Parallel or collinear
	if (abs(r_cross_s) < 0.0001f) return false;
	
	float t = (q_p.x * s.y - q_p.y * s.x) / r_cross_s;
	float u = q_p_cross_r / r_cross_s;
	
	return (t >= 0.0f && t <= 1.0f && u >= 0.0f && u <= 1.0f);
}

// Update AABB rectangle from MeshBoundingBox
void updateAABBFromMesh(Entity entity, const Motion& motion, const MeshBoundingBox& meshBB)
{
	if (!registry.aabb.has(entity))
		return;
	
	AxisAlignedBoundingBox& aabb = registry.aabb.get(entity);
	
	// Initialize to extreme
	aabb.min = vec2(std::numeric_limits<float>::max());
	aabb.max = vec2(std::numeric_limits<float>::lowest());
	
	// Transform all edge vertices to world space and find min/max
	for (const Edge& edge : meshBB.edges)
	{
		vec2 v0_world = transformPoint2D(edge.vertices.first, motion);
		vec2 v1_world = transformPoint2D(edge.vertices.second, motion);
		
		// Update min and max
		aabb.min.x = std::min(aabb.min.x, std::min(v0_world.x, v1_world.x));
		aabb.min.y = std::min(aabb.min.y, std::min(v0_world.y, v1_world.y));
		aabb.max.x = std::max(aabb.max.x, std::max(v0_world.x, v1_world.x));
		aabb.max.y = std::max(aabb.max.y, std::max(v0_world.y, v1_world.y));
	}
}

// AABB rectangle collision detection
bool collidesAABB(const AxisAlignedBoundingBox& aabb1, const AxisAlignedBoundingBox& aabb2)
{
	// Check for overlap on both axes
	bool x_overlap = (aabb1.min.x <= aabb2.max.x) && (aabb1.max.x >= aabb2.min.x);
	bool y_overlap = (aabb1.min.y <= aabb2.max.y) && (aabb1.max.y >= aabb2.min.y);
	
	return x_overlap && y_overlap;
}

// Project a polygon onto an axis and return the min/max projection values
void project_polygon(const std::vector<vec2>& vertices, const vec2& axis, float& min_proj, float& max_proj)
{
	min_proj = max_proj = glm::dot(vertices[0], axis);
	
	for (size_t i = 1; i < vertices.size(); ++i) {
		float proj = glm::dot(vertices[i], axis);
		if (proj < min_proj) min_proj = proj;
		if (proj > max_proj) max_proj = proj;
	}
}

// Separating Axis Theorem (SAT) collision detection for convex polygons
// Returns true if collision detected, fills collision_info with MTV (Minimum Translation Vector)
bool collides_SAT(const Motion& motion1, const MeshBoundingBox& bbox1,
                  const Motion& motion2, const MeshBoundingBox& bbox2,
                  vec2& mtv_direction, float& mtv_magnitude)
{
	if (!bbox1.is_active || !bbox2.is_active)
		return false;
	
	// Transform all vertices to world space
	std::vector<vec2> vertices1, vertices2;
	vertices1.reserve(bbox1.edges.size());
	vertices2.reserve(bbox2.edges.size());
	
	for (const Edge& edge : bbox1.edges) {
		vertices1.push_back(transformPoint2D(edge.vertices.first, motion1));
	}
	for (const Edge& edge : bbox2.edges) {
		vertices2.push_back(transformPoint2D(edge.vertices.first, motion2));
	}
	
	float min_overlap = std::numeric_limits<float>::max();
	vec2 min_axis(0.0f);
	
	// Test all edge normals from both polygons as separating axes
	auto test_axes = [&](const MeshBoundingBox& bbox, const Motion& motion) -> bool {
		for (const Edge& edge : bbox.edges) {
			// Get the normal in world space
			vec2 axis = glm::normalize(transformVector2D(edge.normal, motion));
			
			// Project both polygons onto this axis
			float min1, max1, min2, max2;
			project_polygon(vertices1, axis, min1, max1);
			project_polygon(vertices2, axis, min2, max2);
			
			// Check for separation
			float overlap1 = max1 - min2;
			float overlap2 = max2 - min1;
			
			if (overlap1 <= 0 || overlap2 <= 0) {
				// Found separating axis - no collision
				return false;
			}
			
			// Track the minimum overlap (MTV)
			float overlap = std::min(overlap1, overlap2);
			if (overlap < min_overlap) {
				min_overlap = overlap;
				min_axis = axis;
				// Ensure MTV points from shape1 to shape2
				vec2 center_diff = motion2.position - motion1.position;
				if (glm::dot(center_diff, axis) < 0) {
					min_axis = -axis;
				}
			}
		}
		return true;
	};
	
	// Test axes from both shapes
	if (!test_axes(bbox1, motion1)) return false;
	if (!test_axes(bbox2, motion2)) return false;
	
	// No separating axis found - collision detected
	mtv_direction = min_axis;
	mtv_magnitude = min_overlap;
	return true;
}

// Continuous Collision Detection using linear sweep
// Returns the time of impact (0 to 1) or -1 if no collision
float compute_time_of_impact(const Motion& motion1, const MeshBoundingBox& bbox1,
                              const Motion& motion2, const MeshBoundingBox& bbox2,
                              float step_seconds)
{
	// Quick check: if not moving relative to each other, skip CCD
	vec2 relative_vel = motion1.velocity - motion2.velocity;
	if (glm::length(relative_vel) < 0.001f) {
		return -1.0f;
	}
	
	// Use binary search to find time of impact
	float t_min = 0.0f;
	float t_max = 1.0f;
	
	for (int iter = 0; iter < MAX_CCD_ITERATIONS; ++iter) {
		float t_mid = (t_min + t_max) * 0.5f;
		
		// Interpolate positions
		Motion test_motion1 = motion1;
		Motion test_motion2 = motion2;
		test_motion1.position = motion1.prev_position + motion1.velocity * (t_mid * step_seconds);
		test_motion2.position = motion2.prev_position + motion2.velocity * (t_mid * step_seconds);
		
		vec2 mtv_dir;
		float mtv_mag;
		bool colliding = collides_SAT(test_motion1, bbox1, test_motion2, bbox2, mtv_dir, mtv_mag);
		
		if (colliding) {
			t_max = t_mid;
		} else {
			t_min = t_mid;
		}
		
		if (t_max - t_min < CCD_EPSILON) {
			break;
		}
	}
	
	return (t_min + t_max) * 0.5f;
}

// Collision physics resolution using impulse
void resolve_collision_physics(Motion& motion1, Motion& motion2, const vec2& collision_normal, 
                       float tunneling_depth, Entity entity1, Entity entity2)
{
	// Check if entity1 is a BossModule - if so, redirect physics to the Boss body
	Entity physics_entity1 = entity1;
	Motion* physics_motion1 = &motion1;
	float mass1 = get_entity_mass(entity1);
	
	if (registry.bossmodules.has(entity1)) {
		const BossModule& bm1 = registry.bossmodules.get(entity1);
		if (bm1.boss && registry.motions.has(bm1.boss)) {
			// Redirect physics interactions to the Boss body
			physics_entity1 = bm1.boss;
			physics_motion1 = &registry.motions.get(bm1.boss);
			mass1 = get_entity_mass(bm1.boss);
		}
	}
	
	// Check if entity2 is a BossModule - if so, redirect physics to the Boss body
	Entity physics_entity2 = entity2;
	Motion* physics_motion2 = &motion2;
	float mass2 = get_entity_mass(entity2);
	
	if (registry.bossmodules.has(entity2)) {
		const BossModule& bm2 = registry.bossmodules.get(entity2);
		if (bm2.boss && registry.motions.has(bm2.boss)) {
			// Redirect physics interactions to the Boss body
			physics_entity2 = bm2.boss;
			physics_motion2 = &registry.motions.get(bm2.boss);
			mass2 = get_entity_mass(bm2.boss);
		}
	}
	
	// Make shells and certain entities "infinitely" heavy when they shouldn't be affected
	bool entity1_is_shell = registry.shells.has(physics_entity1);
	bool entity2_is_shell = registry.shells.has(physics_entity2);
	
	// Check if either entity is an eatable
	bool entity1_is_eatable = registry.eatables.has(physics_entity1);
	bool entity2_is_eatable = registry.eatables.has(physics_entity2);
	
	// Shells and eatables don't get physically bounced by collision (handled by other systems)
	if (entity1_is_shell || entity2_is_shell || entity1_is_eatable || entity2_is_eatable) {
		return;
	}

	// If either entity is a tutorial entity, treat it as effectively immovable (very large mass)
	bool entity1_is_tutorial = registry.tutorialEntities.has(physics_entity1);
	bool entity2_is_tutorial = registry.tutorialEntities.has(physics_entity2);
	// If both are tutorial entities, skip physics resolution entirely
	if (entity1_is_tutorial && entity2_is_tutorial) {
		return;
	}
	const float IMMOVABLE_MASS = 1e8f;
	if (entity1_is_tutorial) mass1 = IMMOVABLE_MASS;
	if (entity2_is_tutorial) mass2 = IMMOVABLE_MASS;
	
	// Calculate relative velocity
	vec2 relative_velocity = physics_motion1->velocity - physics_motion2->velocity;
	float vel_along_normal = glm::dot(relative_velocity, collision_normal);
	
	// Don't resolve if velocities are separating
	if (vel_along_normal > 0) {
		return;
	}
	
	float bounciness_coef = DFLT_BOUNCINESS_COEF;
	
	// Calculate impulse scalar
	float impulse_scalar = -(1.0f + bounciness_coef) * vel_along_normal;
	impulse_scalar /= (1.0f / mass1 + 1.0f / mass2);
	
	// Apply impulse (skip applying to tutorial-marked entities so they don't get pushed)
	vec2 impulse = impulse_scalar * collision_normal;
	if (!entity1_is_tutorial) physics_motion1->velocity += impulse / mass1;
	if (!entity2_is_tutorial) physics_motion2->velocity -= impulse / mass2;

	// Positional correction to prevent tunneling (using tunneling depth)
	const float percent = 0.4f; // tunneling percentage to correct
	const float slop = 0.05f;   // tunneling allowance
	vec2 correction = std::max(tunneling_depth - slop, 0.0f) / (1.0f / mass1 + 1.0f / mass2) * percent * collision_normal;
	// Positional correction to prevent tunneling (apply only to non-tutorial entities)
	if (!entity1_is_tutorial) physics_motion1->position += correction / mass1;
	if (!entity2_is_tutorial) physics_motion2->position -= correction / mass2;
	
	// Apply friction
	// Tangent vector (perpendicular to normal)
	vec2 tangent = relative_velocity - vel_along_normal * collision_normal;
	float tangent_length = glm::length(tangent);
	if (tangent_length > 0.001f) {
		tangent = tangent / tangent_length;
		
		// Calculate friction impulse
		float friction_impulse = -glm::dot(relative_velocity, tangent);
		friction_impulse /= (1.0f / mass1 + 1.0f / mass2);
		
		// Clamp friction impulse (Coulomb's law)
		friction_impulse = glm::clamp(friction_impulse, -abs(impulse_scalar) * DFLT_FRICTION_COEF, 
		                               abs(impulse_scalar) * DFLT_FRICTION_COEF);
		
		// Apply friction impulse (skip tutorial entities)
		vec2 friction = friction_impulse * tangent;
		if (!entity1_is_tutorial) physics_motion1->velocity += friction / mass1;
		if (!entity2_is_tutorial) physics_motion2->velocity -= friction / mass2;
	}
}

// 2D Mesh-based collision detection using SAT (improved version)
// Handles multiple simultaneous collisions by selecting the best collision normal
bool collidesWithMesh(const Motion& motion1, const MeshBoundingBox& bbox1,
                      const Motion& motion2, const MeshBoundingBox& bbox2,
                      std::pair<vec2, vec2>& collision_normals,
                      int& edge_index1, int& edge_index2,
                      float& tunneling_depth)
{
	if (!bbox1.is_active || !bbox2.is_active)
		return false;
	
	vec2 mtv_direction;
	float mtv_magnitude;
	
	if (!collides_SAT(motion1, bbox1, motion2, bbox2, mtv_direction, mtv_magnitude)) {
		return false;
	}
	
	// Store collision normals (MTV direction is the primary collision normal)
	tunneling_depth = mtv_magnitude;

	// Find the edges most aligned with the collision normal for damage system
	edge_index1 = -1;
	edge_index2 = -1;

	vec2 best_normal_entity1 = mtv_direction;
	vec2 best_normal_entity2 = -mtv_direction;
	float max_dot1 = -1.0f;
	float max_dot2 = -1.0f;

	for (int i = 0; i < (int) bbox1.edges.size(); ++i) {
		vec2 normal_world = transformVector2D(bbox1.edges[i].normal, motion1);
		float len_sq = glm::dot(normal_world, normal_world);
		if (len_sq < 0.0001f)
			continue;
		float len = sqrt(len_sq);
		normal_world /= len;
		float dot_val = glm::dot(normal_world, mtv_direction);
		if (dot_val > 0.0001f && dot_val > max_dot1) {
			max_dot1 = dot_val;
			edge_index1 = i;
			best_normal_entity1 = normal_world;
		}
	}

	for (int i = 0; i < (int) bbox2.edges.size(); ++i) {
		vec2 normal_world = transformVector2D(bbox2.edges[i].normal, motion2);
		float len_sq = glm::dot(normal_world, normal_world);
		if (len_sq < 0.0001f)
			continue;
		float len = sqrt(len_sq);
		normal_world /= len;
		float dot_val = glm::dot(normal_world, -mtv_direction);
		if (dot_val > 0.0001f && dot_val > max_dot2) {
			max_dot2 = dot_val;
			edge_index2 = i;
			best_normal_entity2 = normal_world;
		}
	}

	// Fallback to opposite normals if aligned edges were not found
	if (edge_index1 == -1) {
		best_normal_entity1 = mtv_direction;
	}
	if (edge_index2 == -1) {
		best_normal_entity2 = -best_normal_entity1;
	}

	collision_normals.first = best_normal_entity1;
	collision_normals.second = best_normal_entity2;
	
	return true;
}

// This is a SUPER APPROXIMATE check that puts a circle around the bounding boxes and sees
// if the center point of either object is inside the other's bounding-box-circle. You can
// surely implement a more accurate detection
bool collides(const Motion& motion1, const Motion& motion2)
{
	vec2 dp = motion1.position - motion2.position;
	float dist_squared = dot(dp,dp);
	const vec2 other_bonding_box = get_bounding_box(motion1) / 2.f;
	const float other_r_squared = dot(other_bonding_box, other_bonding_box);
	const vec2 my_bonding_box = get_bounding_box(motion2) / 2.f;
	const float my_r_squared = dot(my_bonding_box, my_bonding_box);
	const float r_squared = max(other_r_squared, my_r_squared);
	if (dist_squared < r_squared)
		return true;
	return false;
}

void PhysicsSystem::step(float elapsed_ms)
{
	// Move entities based on how much time has passed, this is to (partially) avoid
	// having entities move at different speed based on the machine.
	auto& motion_registry = registry.motions;
	const float step_seconds = elapsed_ms / 1000.f;
	
	// Build spatial hash for broad-phase collision detection
	SpatialHash spatial_hash;
	
	for(uint i = 0; i< motion_registry.size(); i++)
	{
		Motion& motion = motion_registry.components[i];
		Entity entity = motion_registry.entities[i];
		
		// Store previous position before updating (for collision ricochet and Continuous Collision Detection)
		motion.prev_position = motion.position;
		motion.prev_velocity = motion.velocity;
		
		// Update position
		motion.position += motion.velocity * step_seconds;
		
		// Update AABB rectangle for entities who have MeshBoundingBox
		if (registry.meshBoundingBoxes.has(entity) && registry.aabb.has(entity))
		{
			const MeshBoundingBox& meshBB = registry.meshBoundingBoxes.get(entity);
			updateAABBFromMesh(entity, motion, meshBB);
			
			// Insert into spatial hash using mesh vertices directly
			spatial_hash.insert(entity, motion, meshBB);
		}
	}

	// Check for collisions using spatial hash acceleration structure
	ComponentContainer<Motion> &motion_container = registry.motions;
	
	for(uint i = 0; i<motion_container.components.size(); i++)
	{
		Motion& motion_i = motion_container.components[i];
		Entity entity_i = motion_container.entities[i];
		
		// Skip if no AABB (can't use spatial hash)
		if (!registry.aabb.has(entity_i)) {
			continue;
		}
		
		const AxisAlignedBoundingBox& aabb_i = registry.aabb.get(entity_i);
		
		// Query spatial hash for potential collisions
		std::vector<Entity> potential_collisions;
		spatial_hash.query(aabb_i, potential_collisions);
		
		// Check each potential collision
		for (Entity entity_j : potential_collisions)
		{
			// Skip self-collision
			if (entity_i == entity_j) {
				continue;
			}
			
			// Skip if already processed (only process each pair once)
			if (entity_i >= entity_j) {
				continue;
			}
			
			if (!registry.motions.has(entity_j)) {
				continue;
			}
			
			Motion& motion_j = registry.motions.get(entity_j);
			
			bool collision_detected = false;
			std::pair<vec2, vec2> collision_normals = std::make_pair(vec2(0), vec2(0));
			int edge_index_i = -1;
			int edge_index_j = -1;
			float tunneling_depth = 0.0f;
			
			// Check if both entities have mesh bounding boxes
			bool has_mesh_i = registry.meshBoundingBoxes.has(entity_i);
			bool has_mesh_j = registry.meshBoundingBoxes.has(entity_j);
			
			if (has_mesh_i && has_mesh_j)
			{
				// AABB broad-phase already passed (entity was in spatial hash query)
				// precise SAT narrow-phase below:
				MeshBoundingBox& bbox_i = registry.meshBoundingBoxes.get(entity_i);
				MeshBoundingBox& bbox_j = registry.meshBoundingBoxes.get(entity_j);
				collision_detected = collidesWithMesh(motion_i, bbox_i, motion_j, bbox_j, 
				                                       collision_normals, edge_index_i, edge_index_j,
				                                       tunneling_depth);
				
				// If collision detected, apply physics resolution
				// Skip physics resolution if entities have parent-child attachment
				if (collision_detected) {
					bool is_attached = false;
					// Check if entity_i is attached to entity_j
					if (registry.attaches.has(entity_i)) {
						if (registry.attaches.get(entity_i).parent == entity_j) {
							is_attached = true;
						}
					}
					// Check if entity_j is attached to entity_i
					if (registry.attaches.has(entity_j)) {
						if (registry.attaches.get(entity_j).parent == entity_i) {
							is_attached = true;
						}
					}
					
					// Skip physics resolution if both entities are BossModules && attached to same Boss body
					bool same_boss_body = false;
					if (registry.bossmodules.has(entity_i) && registry.bossmodules.has(entity_j)) {
						const BossModule& bm_i = registry.bossmodules.get(entity_i);
						const BossModule& bm_j = registry.bossmodules.get(entity_j);
						if (bm_i.boss == bm_j.boss) {
							same_boss_body = true;
						}
					}
					
					if (!is_attached && !same_boss_body) {
						resolve_collision_physics(motion_i, motion_j, collision_normals.second, 
						                  tunneling_depth, entity_i, entity_j);
					}
				}
			}
			else
			{
				// Fall back to simple circular collision detection
				collision_detected = collides(motion_i, motion_j);
			}
			
			if (collision_detected)
			{
				// Create collision event only once for entity_i
				// collision_normals.first = normal from entity_i's edge
				// collision_normals.second = normal from entity_j's edge
				// Assume: Collision resolution systems will handle both ways appropriately
				Collision collision_i(entity_j);
				collision_i.collision_normals = collision_normals;
				collision_i.edge_index_entity = edge_index_i;
				collision_i.edge_index_other = edge_index_j;
				registry.collisions.emplace_with_duplicates(entity_i, collision_i);
			}
		}
	}
}