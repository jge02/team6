// internal
#include "physics_system.hpp"
#include "world_init.hpp"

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

// 2D Mesh-based collision detection using edges
// Handles multiple simultaneous collisions by selecting the best collision normal
bool collidesWithMesh(const Motion& motion1, const MeshBoundingBox& bbox1,
                      const Motion& motion2, const MeshBoundingBox& bbox2,
                      std::pair<vec2, vec2>& collision_normals,
                      int& edge_index1, int& edge_index2)
{
	if (!bbox1.is_active || !bbox2.is_active)
		return false;
	
	// Pre-compute relative velocity once for priority calculations
	const vec2 relative_velocity = motion1.velocity - motion2.velocity;
	const float rel_vel_length_sq = glm::dot(relative_velocity, relative_velocity);
	const bool has_relative_motion = (rel_vel_length_sq > 0.000001f);
	vec2 rel_vel_dir(0.0f);
	
	if (has_relative_motion) {
		rel_vel_dir = relative_velocity * glm::inversesqrt(rel_vel_length_sq);
	}
	
	// Store all colliding edges to handle multiple simultaneous collisions
	struct CollisionInfo {
		int idx1;
		int idx2;
		vec2 normal1;
		vec2 normal2;
		float priority; // for picking the best collision, based on direction difference between normal and relative velocity
	};
	std::vector<CollisionInfo> collisions;
	collisions.reserve(3); // Reserve space to avoid reallocation
	
	// Test each edge from bbox1 against each edge from bbox2
	int idx1 = 0;
	for (const Edge& edge1 : bbox1.edges)
	{
		// Transform edge1 to world space
		const vec2 e1_v0_world = transformPoint2D(edge1.vertices.first, motion1);
		const vec2 e1_v1_world = transformPoint2D(edge1.vertices.second, motion1);
		
		int idx2 = 0;
		for (const Edge& edge2 : bbox2.edges)
		{
			// Transform edge2 to world space
			const vec2 e2_v0_world = transformPoint2D(edge2.vertices.first, motion2);
			const vec2 e2_v1_world = transformPoint2D(edge2.vertices.second, motion2);
			
			// Check if edges intersect
			if (segmentsIntersect(e1_v0_world, e1_v1_world, e2_v0_world, e2_v1_world))
			{
				// Transform normals to world space (normals are already normalized in local space)
				const vec2 normal1_world = glm::normalize(transformVector2D(edge1.normal, motion1));
				const vec2 normal2_world = glm::normalize(transformVector2D(edge2.normal, motion2));
				
				// Calculate priority: prefer normals that oppose the relative velocity
				float priority = 0.0f;
				if (has_relative_motion) {
					// dot product: -1 (opposing) is best, +1 (same direction) is worst
					priority = -glm::dot(rel_vel_dir, normal2_world);
				}
				
				collisions.push_back({idx1, idx2, normal1_world, normal2_world, priority});
			}
			idx2++;
		}
		idx1++;
	}
	
	// If no collisions found
	if (collisions.empty()) {
		return false;
	}
	
	// Select the collision with the most opposing to velocity
	const CollisionInfo* best = &collisions[0];
	for (size_t i = 1; i < collisions.size(); ++i) {
		if (collisions[i].priority > best->priority) {
			best = &collisions[i];
		}
	}
	
	// Store the best collision data
	collision_normals = std::make_pair(best->normal1, best->normal2);
	edge_index1 = best->idx1;
	edge_index2 = best->idx2;
	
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
	
	for(uint i = 0; i< motion_registry.size(); i++)
	{
		Motion& motion = motion_registry.components[i];
		Entity entity = motion_registry.entities[i];
		
		// Store previous position before updating (for collision ricochet)
		motion.prev_position = motion.position;
		
		// Update position
		motion.position += motion.velocity * step_seconds;
		
		// Update AABB rectangle for entities who have MeshBoundingBox
		if (registry.meshBoundingBoxes.has(entity) && registry.aabb.has(entity))
		{
			const MeshBoundingBox& meshBB = registry.meshBoundingBoxes.get(entity);
			updateAABBFromMesh(entity, motion, meshBB);
		}
	}

	// Check for collisions between all moving entities
    ComponentContainer<Motion> &motion_container = registry.motions;
	for(uint i = 0; i<motion_container.components.size(); i++)
	{
		Motion& motion_i = motion_container.components[i];
		Entity entity_i = motion_container.entities[i];
		
		// note starting j at i+1 to compare all (i,j) pairs only once (and to not compare with itself)
		for(uint j = i+1; j<motion_container.components.size(); j++)
		{
			Motion& motion_j = motion_container.components[j];
			Entity entity_j = motion_container.entities[j];
			
			bool collision_detected = false;
			std::pair<vec2, vec2> collision_normals = std::make_pair(vec2(0), vec2(0));
			int edge_index_i = -1;
			int edge_index_j = -1;
			
			// Check if both entities have mesh bounding boxes
			bool has_mesh_i = registry.meshBoundingBoxes.has(entity_i);
			bool has_mesh_j = registry.meshBoundingBoxes.has(entity_j);
			
			if (has_mesh_i && has_mesh_j)
			{
				// Multi-step collision detection:
				// AABB rectangle broad-phase
				bool aabb_collision = false;
				if (registry.aabb.has(entity_i) && registry.aabb.has(entity_j))
				{
					const AxisAlignedBoundingBox& aabb_i = registry.aabb.get(entity_i);
					const AxisAlignedBoundingBox& aabb_j = registry.aabb.get(entity_j);
					aabb_collision = collidesAABB(aabb_i, aabb_j);
				}
				else
				{
					// If AABB not available (should not happen, just in case), assume potential collision
					aabb_collision = true;
				}
				
				// AABB collision detected -> mesh-mesh collision narrow-phase
				if (aabb_collision)
				{					
					MeshBoundingBox& bbox_i = registry.meshBoundingBoxes.get(entity_i);
					MeshBoundingBox& bbox_j = registry.meshBoundingBoxes.get(entity_j);
					collision_detected = collidesWithMesh(motion_i, bbox_i, motion_j, bbox_j, collision_normals, edge_index_i, edge_index_j);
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