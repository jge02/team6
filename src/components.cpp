#include "components.hpp"
#include "systems/render_system.hpp" // for gl_has_errors

#define STB_IMAGE_IMPLEMENTATION
#include "../ext/stb_image/stb_image.h"

// stlib
#include <iostream>
#include <sstream>
#include <map>

Debug debugging;

// OBJ loader for textured meshes (with UV coordinates)
bool Mesh::loadFromOBJFile(std::string obj_path, std::vector<TexturedVertex>& out_vertices, std::vector<uint16_t>& out_vertex_indices, vec2& out_size, float rotation_angle)
{
#ifdef _MSC_VER
#pragma warning(disable:4996)
#endif

	printf("Loading OBJ file %s...\n", obj_path.c_str());
	
	std::vector<vec3> temp_positions;
	std::vector<vec2> temp_uvs;
	std::vector<uint16_t> position_indices, uv_indices;

	FILE* file = fopen(obj_path.c_str(), "r");
	if (file == NULL) {
		std::cerr << "Impossible to open the file! Are you in the right path?" << std::endl;
		return false;
	}

	while (1) {
		char lineHeader[128];
		int res = fscanf(file, "%s", lineHeader);
		if (res == EOF)
			break;

		if (strcmp(lineHeader, "v") == 0) {
			vec3 position;
			fscanf(file, "%f %f %f\n", &position.x, &position.y, &position.z);
			temp_positions.push_back(position);
		}
		else if (strcmp(lineHeader, "vt") == 0) {
			vec2 uv;
			fscanf(file, "%f %f\n", &uv.x, &uv.y);
			uv.y = -uv.y; // Invert V coordinate for OpenGL
			temp_uvs.push_back(uv);
		}
		else if (strcmp(lineHeader, "vn") == 0) {
			// Skip normals
			char stupidBuffer[1000];
			fgets(stupidBuffer, 1000, file);
		}
		else if (strcmp(lineHeader, "f") == 0) {
			unsigned int vertexIndex[3], uvIndex[3], normalIndex[3];
			
			// Try format: v/vt/vn
			int matches = fscanf(file, "%d/%d/%d %d/%d/%d %d/%d/%d\n",
				&vertexIndex[0], &uvIndex[0], &normalIndex[0],
				&vertexIndex[1], &uvIndex[1], &normalIndex[1],
				&vertexIndex[2], &uvIndex[2], &normalIndex[2]);
			
			if (matches != 9) {
				// Try format: v/vt (Blender export without normals)
				// Note: first vertex/uv was already consumed, read the rest
				matches = fscanf(file, "%d/%d %d/%d\n",
					&vertexIndex[1], &uvIndex[1],
					&vertexIndex[2], &uvIndex[2]);
				
				if (matches != 4) {
					printf("File can't be read by our parser. Expected v/vt or v/vt/vn format\n");
					fclose(file);
					return false;
				}
			}
			
			// Store indices (OBJ is 1-indexed, OpenGL is 0-indexed)
			position_indices.push_back(vertexIndex[0] - 1);
			position_indices.push_back(vertexIndex[1] - 1);
			position_indices.push_back(vertexIndex[2] - 1);
			uv_indices.push_back(uvIndex[0] - 1);
			uv_indices.push_back(uvIndex[1] - 1);
			uv_indices.push_back(uvIndex[2] - 1);
		}
		else {
			// Comment or unknown, skip line
			char stupidBuffer[1000];
			fgets(stupidBuffer, 1000, file);
		}
	}
	fclose(file);

	// Now we need to create TexturedVertex array by combining positions and UVs
	// OBJ format can have different indices for positions and UVs, so we need to create unique vertices
	std::map<std::pair<int, int>, uint16_t> vertex_map;
	
	for (size_t i = 0; i < position_indices.size(); i++) {
		int pos_idx = position_indices[i];
		int uv_idx = uv_indices[i];
		auto key = std::make_pair(pos_idx, uv_idx);
		
		// Check if this combination already exists
		if (vertex_map.find(key) == vertex_map.end()) {
			// Create new vertex
			TexturedVertex vertex;
			vertex.position = temp_positions[pos_idx];
			vertex.texcoord = temp_uvs[uv_idx];
			out_vertices.push_back(vertex);
			vertex_map[key] = out_vertices.size() - 1;
		}
		
		out_vertex_indices.push_back(vertex_map[key]);
	}

	// Compute bounds
	vec3 max_position = { -99999,-99999,-99999 };
	vec3 min_position = { 99999,99999,99999 };
	for (TexturedVertex& v : out_vertices) {
		max_position = glm::max(max_position, v.position);
		min_position = glm::min(min_position, v.position);
	}
	if (abs(max_position.z - min_position.z) < 0.001)
		max_position.z = min_position.z + 1;

	vec3 size3d = max_position - min_position;
	out_size = size3d;

	// Normalize mesh to range -0.5 ... 0.5
	for (TexturedVertex& v : out_vertices)
		v.position = ((v.position - min_position) / size3d) - vec3(0.5f, 0.5f, 0.5f);

	// Apply rotation if specified (rotates mesh geometry for alignment)
	if (rotation_angle != 0.f) {
		float cos_a = cos(rotation_angle);
		float sin_a = sin(rotation_angle);
		for (TexturedVertex& v : out_vertices) {
			float x = v.position.x;
			float y = v.position.y;
			v.position.x = x * cos_a - y * sin_a;
			v.position.y = x * sin_a + y * cos_a;
		}
	}

	return true;
}

// Generate a 2D mesh-based bounding box from textured vertex data and indices
// Only extracts outer hull edges (no duplicate internal edges)
MeshBoundingBox generateMeshBoundingBox(const std::vector<TexturedVertex>& vertices, const std::vector<uint16_t>& indices)
{
	MeshBoundingBox bbox;
	
	// Early return for invalid input
	if (vertices.empty() || indices.size() < 3)
	{
		return bbox;
	}
	
	// Use a map to track edge usage with the triangle center that shares it
	// key = sorted vertex pair, value = triangle center (only outer edges have exactly one)
	std::map<std::pair<uint16_t, uint16_t>, vec2> edge_to_triangle_center;
	
	// Process triangles (indices are in groups of 3)
	const size_t num_triangles = indices.size() / 3;
	for (size_t tri_idx = 0; tri_idx < num_triangles; ++tri_idx)
	{
		const size_t base_idx = tri_idx * 3;
		const uint16_t idx0 = indices[base_idx];
		const uint16_t idx1 = indices[base_idx + 1];
		const uint16_t idx2 = indices[base_idx + 2];
		
		// Get triangle vertices (use only x,y for 2D)
		const vec2 v0(vertices[idx0].position.x, vertices[idx0].position.y);
		const vec2 v1(vertices[idx1].position.x, vertices[idx1].position.y);
		const vec2 v2(vertices[idx2].position.x, vertices[idx2].position.y);
		
		// Calculate triangle centroid
		const vec2 triangle_center = (v0 + v1 + v2) / 3.0f;
		
		// Process three edges of the triangle (store as sorted pairs to detect duplicates)
		const std::pair<uint16_t, uint16_t> edge_keys[3] = {
			{std::min(idx0, idx1), std::max(idx0, idx1)},
			{std::min(idx1, idx2), std::max(idx1, idx2)},
			{std::min(idx2, idx0), std::max(idx2, idx0)}
		};
		
		for (const auto& key : edge_keys)
		{
			// If edge already exists, mark it as internal (erase it)
			// Otherwise, add it with the triangle center
			if (edge_to_triangle_center.find(key) != edge_to_triangle_center.end())
			{
				edge_to_triangle_center.erase(key);
			}
			else
			{
				edge_to_triangle_center[key] = triangle_center;
			}
		}
	}
	
	// Reserve space for outer edges to avoid reallocations
	bbox.edges.reserve(edge_to_triangle_center.size());
	
	// Extract outer edges and calculate their normals
	for (const auto& entry : edge_to_triangle_center)
	{
		const auto& edge_key = entry.first;
		const vec2& triangle_center = entry.second;
		const uint16_t idx0 = edge_key.first;
		const uint16_t idx1 = edge_key.second;
		
		const vec2 v0(vertices[idx0].position.x, vertices[idx0].position.y);
		const vec2 v1(vertices[idx1].position.x, vertices[idx1].position.y);
		
		// Calculate edge vector and perpendicular normal (rotated 90° Counter-Clockwise)
		const vec2 edge_vec = v1 - v0;
		vec2 normal(-edge_vec.y, edge_vec.x);
		normal = glm::normalize(normal);
		
		// Ensure normal points outward (away from triangle center)
		const vec2 edge_center = (v0 + v1) * 0.5f;
		const vec2 center_to_edge = edge_center - triangle_center;
		if (glm::dot(normal, center_to_edge) < 0.0f)
		{
			normal = -normal;
		}
		
		// Create and add the edge
		Edge edge;
		edge.vertices[0] = v0;
		edge.vertices[1] = v1;
		edge.normal = normal;
		bbox.edges.push_back(edge);
	}
	
	return bbox;
}
