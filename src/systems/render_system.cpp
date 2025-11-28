// internal
#include "render_system.hpp"
#include "font_system.hpp"
#include "game_config.hpp"
#include <SDL.h>
#include <iostream>
#include <algorithm>
#include <cstddef>
#include <vector>
#include <cmath>

#include "tiny_ecs_registry.hpp"


extern ECSRegistry registry;

namespace {
	struct ParticleInstanceGPU {
		vec2 position;
		float size;
		float rotation;
		vec4 color;
	};
}

void RenderSystem::drawTexturedMesh(Entity entity,
									const mat3 &projection)
{
	Motion &motion = registry.motions.get(entity);
	// Transformation code, see Rendering and Transformation in the template
	// specification for more info Incrementally updates transformation matrix,
	// thus ORDER IS IMPORTANT
	Transform transform;
	transform.translate(motion.position);
	transform.rotate(motion.angle);
	transform.scale(motion.scale);

	assert(registry.renderRequests.has(entity));
	const RenderRequest &render_request = registry.renderRequests.get(entity);

	const GLuint used_effect_enum = (GLuint)render_request.used_effect;
	assert(used_effect_enum != (GLuint)EFFECT_ASSET_ID::EFFECT_COUNT);
	const GLuint program = (GLuint)effects[used_effect_enum];

	// Setting shaders
	glUseProgram(program);
	gl_has_errors();

	assert(render_request.used_geometry != GEOMETRY_BUFFER_ID::GEOMETRY_COUNT);
	const GLuint vbo = vertex_buffers[(GLuint)render_request.used_geometry];
	const GLuint ibo = index_buffers[(GLuint)render_request.used_geometry];

	// Setting vertex and index buffers
	glBindBuffer(GL_ARRAY_BUFFER, vbo);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo);
	gl_has_errors();

	// Input data location as in the vertex buffer
	if (render_request.used_effect == EFFECT_ASSET_ID::TEXTURED)
	{
		GLint in_position_loc = glGetAttribLocation(program, "in_position");
		GLint in_texcoord_loc = glGetAttribLocation(program, "in_texcoord");
		GLint alpha_uloc = glGetUniformLocation(program, "alpha");
		GLint light_up_uloc = glGetUniformLocation(program, "light_up");
		GLint locScale = glGetUniformLocation(program, "uUvScale");
		GLint locOffset = glGetUniformLocation(program, "uUvOffset");
		GLint invincible_loc = glGetUniformLocation(program, "is_invincible");
		GLint invincible_timer_loc = glGetUniformLocation(program, "invincible_timer_ms");
		GLint is_hit_flash_loc = glGetUniformLocation(program, "is_hit_flash");
	

		gl_has_errors();
		assert(in_texcoord_loc >= 0);

		glEnableVertexAttribArray(in_position_loc);
		glVertexAttribPointer(in_position_loc, 3, GL_FLOAT, GL_FALSE,
							  sizeof(TexturedVertex), (void *)0);
		gl_has_errors();

		glEnableVertexAttribArray(in_texcoord_loc);
		glVertexAttribPointer(
			in_texcoord_loc, 2, GL_FLOAT, GL_FALSE, sizeof(TexturedVertex),
			(void *)sizeof(
				vec3)); // note the stride to skip the preceeding vertex position

		
		// Set flickerOpacity's alpha uniform
		float alpha = 1.0f; 
		if (registry.flickerOpacities.has(entity)) { 
			alpha = registry.flickerOpacities.get(entity).alpha;
		}
		if (alpha_uloc >= 0) glUniform1f(alpha_uloc, alpha);

		// Set light up uniform
		int is_light_up = registry.lightUps.has(entity) ? 1 : 0;
		if (light_up_uloc >= 0) glUniform1i(light_up_uloc, is_light_up);

		//set information for invincibility
		bool invincible = false;
		float timer = 0.f;

		if (registry.invincibles.has(entity)) {
			const Invincible& inv = registry.invincibles.get(entity);
			invincible = inv.enabled;
			timer = inv.timer_ms;
		}
		//override if dead
		if (registry.deathTimers.has(entity))
			invincible = false;

		glUniform1i(invincible_loc, invincible);
		glUniform1f(invincible_timer_loc, timer);


		int is_hit_flash = registry.hitFlashes.has(entity) ? 1 : 0;
		if (is_hit_flash_loc >= 0)
			glUniform1i(is_hit_flash_loc, is_hit_flash);

		//set information for animation
		float sx = 1.f, sy = 1.f;
		float ox = 0.f, oy = 0.f;

		if (registry.subtextureUVs.has(entity)) {
			const auto& st = registry.subtextureUVs.get(entity);
			sx = st.uvScale.x;  sy = st.uvScale.y;
			ox = st.uvOffset.x; oy = st.uvOffset.y;
		}

		if (locScale >= 0) glUniform2f(locScale, sx, sy);
		if (locOffset >= 0) glUniform2f(locOffset, ox, oy);
		gl_has_errors();

		gl_has_errors();

		// Enabling and binding texture to slot 0
		glActiveTexture(GL_TEXTURE0);
		gl_has_errors();

		assert(registry.renderRequests.has(entity));
		GLuint texture_id =
			texture_gl_handles[(GLuint)registry.renderRequests.get(entity).used_texture];

		glBindTexture(GL_TEXTURE_2D, texture_id);
		gl_has_errors();
	}
	else if (render_request.used_effect == EFFECT_ASSET_ID::SALMON || render_request.used_effect == EFFECT_ASSET_ID::EGG)
	{
		GLint in_position_loc = glGetAttribLocation(program, "in_position");
		GLint in_color_loc = glGetAttribLocation(program, "in_color");
		gl_has_errors();

		glEnableVertexAttribArray(in_position_loc);
		glVertexAttribPointer(in_position_loc, 3, GL_FLOAT, GL_FALSE,
							  sizeof(ColoredVertex), (void *)0);
		gl_has_errors();

		glEnableVertexAttribArray(in_color_loc);
		glVertexAttribPointer(in_color_loc, 3, GL_FLOAT, GL_FALSE,
							  sizeof(ColoredVertex), (void *)sizeof(vec3));
		gl_has_errors();

		if (render_request.used_effect == EFFECT_ASSET_ID::SALMON)
		{
			// Light up?
			GLint light_up_uloc = glGetUniformLocation(program, "light_up");
			assert(light_up_uloc >= 0);

			int is_light_up = registry.lightUps.has(entity) ? 1 : 0;
			glUniform1i(light_up_uloc, is_light_up);

			gl_has_errors();
		}
	}
	else if (render_request.used_effect == EFFECT_ASSET_ID::SCROLLING_BACKGROUND)
	{
		GLint in_position_loc = glGetAttribLocation(program, "in_position");
		GLint in_texcoord_loc = glGetAttribLocation(program, "in_texcoord");
		gl_has_errors();

		glEnableVertexAttribArray(in_position_loc);
		glVertexAttribPointer(in_position_loc, 3, GL_FLOAT, GL_FALSE,
			sizeof(TexturedVertex), (void*)0);
		glEnableVertexAttribArray(in_texcoord_loc);
		glVertexAttribPointer(in_texcoord_loc, 2, GL_FLOAT, GL_FALSE,
			sizeof(TexturedVertex), (void*)sizeof(vec3));
		gl_has_errors();

		// Bind the texture for this background entity
		glActiveTexture(GL_TEXTURE0);
		GLuint texture_id = texture_gl_handles[
			(GLuint)registry.renderRequests.get(entity).used_texture];
		glBindTexture(GL_TEXTURE_2D, texture_id);
		gl_has_errors();

		// === Set time and scroll speed uniforms ===
		GLint time_loc = glGetUniformLocation(program, "time");
		GLint vscroll_loc = glGetUniformLocation(program, "vertical_speed");
		GLint hscroll_loc = glGetUniformLocation(program, "horizontal_speed");

		
		float v_speed = 0.0f;
		float h_speed = 0.0f;
		if (registry.scrollSpeeds.has(entity)) {
			const ScrollSpeed& s = registry.scrollSpeeds.get(entity);
			v_speed = s.vertical;
			h_speed = s.horizontal;
		}

		glUniform1f(time_loc, game_time);
		glUniform1f(vscroll_loc, v_speed);
		glUniform1f(hscroll_loc, h_speed);
		gl_has_errors();
	
	}

	else if (render_request.used_effect == EFFECT_ASSET_ID::TEXT)
	{
		GLint in_position_loc = glGetAttribLocation(program, "in_position");
		GLint in_texcoord_loc = glGetAttribLocation(program, "in_texcoord");
		gl_has_errors();

		glEnableVertexAttribArray(in_position_loc);
		glVertexAttribPointer(in_position_loc, 3, GL_FLOAT, GL_FALSE,
			sizeof(TexturedVertex), (void*)0);
		glEnableVertexAttribArray(in_texcoord_loc);
		glVertexAttribPointer(in_texcoord_loc, 2, GL_FLOAT, GL_FALSE,
			sizeof(TexturedVertex), (void*)sizeof(vec3));
		gl_has_errors();

		// Bind font atlas texture
		glActiveTexture(GL_TEXTURE0);
		GLuint texture_id = texture_gl_handles[(GLuint)TEXTURE_ASSET_ID::FONT_ATLAS];
		glBindTexture(GL_TEXTURE_2D, texture_id);
		gl_has_errors();

		// Set text color uniform
		if (registry.texts.has(entity)) {
			const Text& text_comp = registry.texts.get(entity);
			GLint text_color_loc = glGetUniformLocation(program, "text_color");
			glUniform3fv(text_color_loc, 1, (float*)&text_comp.color);
		}

		// Set alpha uniform
		float alpha = 1.0f;
		if (registry.flickerOpacities.has(entity)) {
			alpha = registry.flickerOpacities.get(entity).alpha;
		}
		GLint alpha_loc = glGetUniformLocation(program, "alpha");
		if (alpha_loc >= 0) glUniform1f(alpha_loc, alpha);

		gl_has_errors();
	}
	else
	{
		assert(false && "Type of render request not supported");
	}

	// Getting uniform locations for glUniform* calls
	GLint color_uloc = glGetUniformLocation(program, "fcolor");
	const vec3 color = registry.colors.has(entity) ? registry.colors.get(entity) : vec3(1);
	glUniform3fv(color_uloc, 1, (float *)&color);
	gl_has_errors();

	// Get number of indices from index buffer, which has elements uint16_t
	GLint size = 0;
	glGetBufferParameteriv(GL_ELEMENT_ARRAY_BUFFER, GL_BUFFER_SIZE, &size);
	gl_has_errors();

	GLsizei num_indices = size / sizeof(uint16_t);
	// GLsizei num_triangles = num_indices / 3;

	GLint currProgram;
	glGetIntegerv(GL_CURRENT_PROGRAM, &currProgram);
	// Setting uniform values to the currently bound program
	GLuint transform_loc = glGetUniformLocation(currProgram, "transform");
	glUniformMatrix3fv(transform_loc, 1, GL_FALSE, (float *)&transform.mat);
	GLuint projection_loc = glGetUniformLocation(currProgram, "projection");
	glUniformMatrix3fv(projection_loc, 1, GL_FALSE, (float *)&projection);
	gl_has_errors();
	// Drawing of num_indices/3 triangles specified in the index buffer
	glDrawElements(GL_TRIANGLES, num_indices, GL_UNSIGNED_SHORT, nullptr);
	gl_has_errors();
}

void RenderSystem::drawParticleEmitter(Entity entity, const mat3& projection)
{
	if (!registry.particleEmitters.has(entity))
		return;

	const ParticleEmitter& emitter = registry.particleEmitters.get(entity);
	if (emitter.particles.empty())
		return;

	if (particle_instance_vbo == 0)
		glGenBuffers(1, &particle_instance_vbo);

	assert(registry.renderRequests.has(entity));
	const RenderRequest& render_request = registry.renderRequests.get(entity);
	const GLuint vbo = vertex_buffers[(GLuint)render_request.used_geometry];
	const GLuint ibo = index_buffers[(GLuint)render_request.used_geometry];

	// Prepare GPU data
	std::vector<ParticleInstanceGPU> gpu_instances;
	gpu_instances.reserve(emitter.particles.size());
	for (const ParticleState& particle : emitter.particles) {
		ParticleInstanceGPU gpu_data;
		gpu_data.position = particle.position;
		gpu_data.size = particle.current_size;
		gpu_data.rotation = particle.rotation;
		gpu_data.color = vec4(particle.current_color, particle.current_alpha);
		gpu_instances.push_back(gpu_data);
	}

	const GLuint program = effects[(GLuint)EFFECT_ASSET_ID::PARTICLE];
	glUseProgram(program);
	gl_has_errors();

	glBindBuffer(GL_ARRAY_BUFFER, vbo);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo);

	GLint in_position_loc = glGetAttribLocation(program, "in_position");
	GLint in_texcoord_loc = glGetAttribLocation(program, "in_texcoord");
	glEnableVertexAttribArray(in_position_loc);
	glVertexAttribPointer(in_position_loc, 3, GL_FLOAT, GL_FALSE,
		sizeof(TexturedVertex), (void*)0);
	if (in_texcoord_loc >= 0) {
		glEnableVertexAttribArray(in_texcoord_loc);
		glVertexAttribPointer(in_texcoord_loc, 2, GL_FLOAT, GL_FALSE,
			sizeof(TexturedVertex), (void*)sizeof(vec3));
	}

	glBindBuffer(GL_ARRAY_BUFFER, particle_instance_vbo);
	glBufferData(GL_ARRAY_BUFFER, gpu_instances.size() * sizeof(ParticleInstanceGPU), gpu_instances.data(), GL_DYNAMIC_DRAW);

	GLint instance_pos_loc = glGetAttribLocation(program, "instance_position");
	GLint instance_size_loc = glGetAttribLocation(program, "instance_size");
	GLint instance_rotation_loc = glGetAttribLocation(program, "instance_rotation");
	GLint instance_color_loc = glGetAttribLocation(program, "instance_color");

	glEnableVertexAttribArray(instance_pos_loc);
	glVertexAttribPointer(instance_pos_loc, 2, GL_FLOAT, GL_FALSE, sizeof(ParticleInstanceGPU), (void*)offsetof(ParticleInstanceGPU, position));
	glVertexAttribDivisor(instance_pos_loc, 1);

	glEnableVertexAttribArray(instance_size_loc);
	glVertexAttribPointer(instance_size_loc, 1, GL_FLOAT, GL_FALSE, sizeof(ParticleInstanceGPU), (void*)offsetof(ParticleInstanceGPU, size));
	glVertexAttribDivisor(instance_size_loc, 1);

	glEnableVertexAttribArray(instance_rotation_loc);
	glVertexAttribPointer(instance_rotation_loc, 1, GL_FLOAT, GL_FALSE, sizeof(ParticleInstanceGPU), (void*)offsetof(ParticleInstanceGPU, rotation));
	glVertexAttribDivisor(instance_rotation_loc, 1);

	glEnableVertexAttribArray(instance_color_loc);
	glVertexAttribPointer(instance_color_loc, 4, GL_FLOAT, GL_FALSE, sizeof(ParticleInstanceGPU), (void*)offsetof(ParticleInstanceGPU, color));
	glVertexAttribDivisor(instance_color_loc, 1);

	GLint projection_loc = glGetUniformLocation(program, "projection");
	glUniformMatrix3fv(projection_loc, 1, GL_FALSE, (float*)&projection);
	GLint time_loc = glGetUniformLocation(program, "u_time");
	if (time_loc >= 0)
		glUniform1f(time_loc, game_time);

	GLint size = 0;
	glGetBufferParameteriv(GL_ELEMENT_ARRAY_BUFFER, GL_BUFFER_SIZE, &size);
	GLsizei num_indices = size / sizeof(uint16_t);

	glDrawElementsInstanced(GL_TRIANGLES, num_indices, GL_UNSIGNED_SHORT, nullptr, (GLsizei)gpu_instances.size());
	gl_has_errors();

	glVertexAttribDivisor(instance_pos_loc, 0);
	glVertexAttribDivisor(instance_size_loc, 0);
	glVertexAttribDivisor(instance_rotation_loc, 0);
	glVertexAttribDivisor(instance_color_loc, 0);
	glDisableVertexAttribArray(instance_pos_loc);
	glDisableVertexAttribArray(instance_size_loc);
	glDisableVertexAttribArray(instance_rotation_loc);
	glDisableVertexAttribArray(instance_color_loc);
}

// draw the intermediate texture to the screen, with some distortion to simulate
// water
void RenderSystem::drawToScreen()
{
	// global Water Distortion shader effect - log once
	static bool water_distortion_logged = false;
	if (!water_distortion_logged) {
		std::cout << "[SpaceEffect] -> Active." << std::endl;
		water_distortion_logged = true;
	}

	// Setting shaders
	// get the water texture, sprite mesh, and program
	glUseProgram(effects[(GLuint)EFFECT_ASSET_ID::WATER]);
	gl_has_errors();
	// Clearing backbuffer
	int w, h;
	glfwGetFramebufferSize(window, &w, &h); // Note, this will be 2x the resolution given to glfwCreateWindow on retina displays
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
	glViewport(0, 0, w, h);
	glDepthRange(0, 10);
	glClearColor(0.f, 0.f, 0.f, 1.0);
	glClearDepth(1.f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	gl_has_errors();
	// Enabling alpha channel for textures
	glDisable(GL_BLEND);
	// glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glDisable(GL_DEPTH_TEST);

	// Draw the screen texture on the quad geometry
	glBindBuffer(GL_ARRAY_BUFFER, vertex_buffers[(GLuint)GEOMETRY_BUFFER_ID::SCREEN_TRIANGLE]);
	glBindBuffer(
		GL_ELEMENT_ARRAY_BUFFER,
		index_buffers[(GLuint)GEOMETRY_BUFFER_ID::SCREEN_TRIANGLE]); // Note, GL_ELEMENT_ARRAY_BUFFER associates
																	 // indices to the bound GL_ARRAY_BUFFER
	gl_has_errors();
	const GLuint water_program = effects[(GLuint)EFFECT_ASSET_ID::WATER];
	// Set clock
	GLint time_uloc = glGetUniformLocation(water_program, "time");
	GLint dead_timer_uloc = glGetUniformLocation(water_program, "darken_screen_factor");
	GLint color_tint_uloc = glGetUniformLocation(water_program, "color_tint");
	glUniform1f(time_uloc, (float)(game_time * 10.0f));
	
	if (registry.screenStates.has(screen_state_entity)) {
		ScreenState &screen = registry.screenStates.get(screen_state_entity);
		glUniform1f(dead_timer_uloc, screen.darken_screen_factor);
		glUniform3fv(color_tint_uloc, 1, (float*)&screen.color_tint);
	}
	
	gl_has_errors();
	// Set the vertex position and vertex texture coordinates (both stored in the
	// same VBO)
	GLint in_position_loc = glGetAttribLocation(water_program, "in_position");
	glEnableVertexAttribArray(in_position_loc);
	glVertexAttribPointer(in_position_loc, 3, GL_FLOAT, GL_FALSE, sizeof(vec3), (void *)0);
	gl_has_errors();

	// Bind our texture in Texture Unit 0
	glActiveTexture(GL_TEXTURE0);

	glBindTexture(GL_TEXTURE_2D, off_screen_render_buffer_color);
	gl_has_errors();
	// Draw
	glDrawElements(
		GL_TRIANGLES, 3, GL_UNSIGNED_SHORT,
		nullptr); // one triangle = 3 vertices; nullptr indicates that there is
				  // no offset from the bound index buffer
	gl_has_errors();
}

void RenderSystem::drawText(Entity entity, const mat3& projection) {
	// This function handles text-specific rendering logic
	if (!registry.texts.has(entity) || !registry.motions.has(entity)) {
		return;
	}

	const Text& text_comp = registry.texts.get(entity);
	const Motion& motion = registry.motions.get(entity);

	// Skip empty text
	if (text_comp.content.empty()) {
		return;
	}

	// Create font system instance (should be a member in a real implementation)
	static FontSystem font_system;
	static bool font_initialized = false;
	if (!font_initialized) {
		font_system.init();
		font_initialized = true;
	}

	// Generate text geometry
	std::vector<TexturedVertex> vertices;
	std::vector<uint16_t> indices;
	
	font_system.createTextGeometry(text_comp.content, motion.position, text_comp.scale, text_comp.centered, vertices, indices);

	if (vertices.empty()) return;

	// Update the text quad buffer with new geometry
	GLuint vbo = vertex_buffers[(GLuint)GEOMETRY_BUFFER_ID::TEXT_QUAD];
	GLuint ibo = index_buffers[(GLuint)GEOMETRY_BUFFER_ID::TEXT_QUAD];

	glBindBuffer(GL_ARRAY_BUFFER, vbo);
	glBufferData(GL_ARRAY_BUFFER, sizeof(TexturedVertex) * vertices.size(), vertices.data(), GL_DYNAMIC_DRAW);

	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(uint16_t) * indices.size(), indices.data(), GL_DYNAMIC_DRAW);

	gl_has_errors();

	// Use identity transform for text (positions are already in world space)
	Transform transform;

	// Set up text rendering
	const RenderRequest& render_request = registry.renderRequests.get(entity);
	const GLuint program = effects[(GLuint)render_request.used_effect];

	glUseProgram(program);
	gl_has_errors();

	// Set uniforms
	GLint transform_loc = glGetUniformLocation(program, "transform");
	GLint projection_loc = glGetUniformLocation(program, "projection");
	glUniformMatrix3fv(transform_loc, 1, GL_FALSE, (float*)&transform.mat);
	glUniformMatrix3fv(projection_loc, 1, GL_FALSE, (float*)&projection);

	// Set text-specific uniforms
	GLint text_color_loc = glGetUniformLocation(program, "text_color");
	glUniform3fv(text_color_loc, 1, (float*)&text_comp.color);

	GLint alpha_loc = glGetUniformLocation(program, "alpha");
	float alpha = registry.flickerOpacities.has(entity) ? registry.flickerOpacities.get(entity).alpha : 1.0f;
	glUniform1f(alpha_loc, alpha);

	// Set up vertex attributes
	glBindBuffer(GL_ARRAY_BUFFER, vbo);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo);

	GLint in_position_loc = glGetAttribLocation(program, "in_position");
	GLint in_texcoord_loc = glGetAttribLocation(program, "in_texcoord");

	glEnableVertexAttribArray(in_position_loc);
	glVertexAttribPointer(in_position_loc, 3, GL_FLOAT, GL_FALSE, sizeof(TexturedVertex), (void*)0);
	
	glEnableVertexAttribArray(in_texcoord_loc);
	glVertexAttribPointer(in_texcoord_loc, 2, GL_FLOAT, GL_FALSE, sizeof(TexturedVertex), (void*)sizeof(vec3));

	// Bind font atlas texture
	glActiveTexture(GL_TEXTURE0);
	GLuint texture_id = texture_gl_handles[(GLuint)TEXTURE_ASSET_ID::FONT_ATLAS];
	glBindTexture(GL_TEXTURE_2D, texture_id);

	gl_has_errors();

	// Draw the text
	glDrawElements(GL_TRIANGLES, (GLsizei)indices.size(), GL_UNSIGNED_SHORT, nullptr);
	gl_has_errors();
}

inline void RenderSystem::drawReticle(vec2 mouse_pos, const mat3& projection) {
	GLint program = effects[(GLuint)EFFECT_ASSET_ID::SALMON];
	glUseProgram(program);
	gl_has_errors();
	GLint fcolor_loc = glGetUniformLocation(program, "fcolor");
	if (fcolor_loc >= 0) {
		vec3 color = RETICLE_COLOR;
		glUniform3fv(fcolor_loc, 1, (float*)&color);
	}
	vec3 color = RETICLE_COLOR;
	const float distance_from_center = reticle_distance_from_center;
	const float base_offset = distance_from_center + (RETICLE_HEIGHT - DISTANCE_FROM_CENTER);
	std::vector<ColoredVertex> vertices;
	std::vector<uint16_t> indices;
	vertices.reserve(12);
	indices.reserve(12);

	// top
	vertices.push_back({{mouse_pos.x, mouse_pos.y - distance_from_center, 0.f}, color});
	vertices.push_back({{mouse_pos.x - RETICLE_WIDTH / 2.0f, mouse_pos.y - base_offset, 0.f}, color});
	vertices.push_back({{mouse_pos.x + RETICLE_WIDTH / 2.0f, mouse_pos.y - base_offset, 0.f}, color});
	// bottom
	vertices.push_back({{mouse_pos.x, mouse_pos.y + distance_from_center, 0.f}, color});
	vertices.push_back({{mouse_pos.x - RETICLE_WIDTH / 2.0f, mouse_pos.y + base_offset, 0.f}, color});
	vertices.push_back({{mouse_pos.x + RETICLE_WIDTH / 2.0f, mouse_pos.y + base_offset, 0.f}, color});
	// left
	vertices.push_back({{mouse_pos.x - distance_from_center, mouse_pos.y, 0.f}, color});
	vertices.push_back({{mouse_pos.x - base_offset, mouse_pos.y - RETICLE_WIDTH / 2.0f, 0.f}, color});
	vertices.push_back({{mouse_pos.x - base_offset, mouse_pos.y + RETICLE_WIDTH / 2.0f, 0.f}, color});
	// right
	vertices.push_back({{mouse_pos.x + distance_from_center, mouse_pos.y, 0.f}, color});
	vertices.push_back({{mouse_pos.x + base_offset, mouse_pos.y - RETICLE_WIDTH / 2.0f, 0.f}, color});
	vertices.push_back({{mouse_pos.x + base_offset, mouse_pos.y + RETICLE_WIDTH / 2.0f, 0.f}, color});

	for (uint16_t i = 0; i < 12; i++){
		indices.push_back(i);
	} 

	GLuint temp_vbo, temp_ibo; glGenBuffers(1,&temp_vbo); glGenBuffers(1,&temp_ibo);
	glBindBuffer(GL_ARRAY_BUFFER,temp_vbo); glBufferData(GL_ARRAY_BUFFER,sizeof(ColoredVertex)*vertices.size(),vertices.data(),GL_DYNAMIC_DRAW);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,temp_ibo); glBufferData(GL_ELEMENT_ARRAY_BUFFER,sizeof(uint16_t)*indices.size(),indices.data(),GL_DYNAMIC_DRAW);
	GLint in_position_loc = glGetAttribLocation(program,"in_position");
	GLint in_color_loc = glGetAttribLocation(program,"in_color");
	glEnableVertexAttribArray(in_position_loc);
	glVertexAttribPointer(in_position_loc, 3, GL_FLOAT,GL_FALSE, sizeof(ColoredVertex), (void*)0);
	glEnableVertexAttribArray(in_color_loc);
	glVertexAttribPointer(in_color_loc, 3, GL_FLOAT,GL_FALSE, sizeof(ColoredVertex), (void*)sizeof(vec3));
	Transform t; 
	GLint transform_loc = glGetUniformLocation(program, "transform");
	GLint projection_loc = glGetUniformLocation(program, "projection");
	glUniformMatrix3fv(transform_loc, 1, GL_FALSE, (float*) & t.mat);
	glUniformMatrix3fv(projection_loc, 1, GL_FALSE, (float*) & projection);
	GLint light_up_uloc = glGetUniformLocation(program, "light_up");
	if (light_up_uloc >= 0) {
		glUniform1i(light_up_uloc, 0); 
	}
	glDrawElements(GL_TRIANGLES, (GLsizei)indices.size(), GL_UNSIGNED_SHORT, nullptr);
	glDeleteBuffers(1, &temp_vbo);
	glDeleteBuffers(1, &temp_ibo);
}

void RenderSystem::drawSniperAimingLines(const mat3& projection) {
	using namespace GameConfig;
	
	// Find player with sniper aiming mode
	for (Entity player : registry.players.entities) {
		if (!registry.sniperAimingModes.has(player)) continue;
		if (!registry.motions.has(player)) continue;
		if (!registry.gunPoints.has(player)) continue;
		
		const SniperAimingMode& sniper = registry.sniperAimingModes.get(player);
		if (!sniper.active) continue;
		
		const Motion& player_motion = registry.motions.get(player);
		const GunPoint& gunPoint = registry.gunPoints.get(player);
		
		// Collect all gun point offsets
		std::vector<vec2> gun_offsets;
		gun_offsets.push_back(gunPoint.position);
		for (const GunPointSlot& extra : gunPoint.additional_offsets) {
			gun_offsets.push_back(extra.offset);
		}
		// Draw aiming line for each gun point
		GLint program = effects[(GLuint)EFFECT_ASSET_ID::SALMON];
		glUseProgram(program);
		gl_has_errors();
		vec3 line_color = sniper.fired_color_timer_ms > 0.f
			? SniperMode::AIMING_LINE_COLOR_FIRED
			: SniperMode::AIMING_LINE_COLOR;
		GLint fcolor_loc = glGetUniformLocation(program, "fcolor");
		if (fcolor_loc >= 0) {
			glUniform3fv(fcolor_loc, 1, (float*)&line_color);
		}
		
		for (size_t i = 0; i < gun_offsets.size() && i < sniper.raycast_hits.size(); ++i) {
			const vec2& local_offset = gun_offsets[i];
			const SniperAimingMode::RaycastHit& hit = sniper.raycast_hits[i];
			
			// Calculate world position of gun point
			float cos_angle = cosf(player_motion.angle);
			float sin_angle = sinf(player_motion.angle);
			vec2 gun_world_pos = {
				player_motion.position.x + local_offset.x * cos_angle - local_offset.y * sin_angle,
				player_motion.position.y + local_offset.x * sin_angle + local_offset.y * cos_angle
			};
			
			vec2 end_point = hit.hit_point;
			
			// Draw line from gun point to hit point
			vec2 direction = end_point - gun_world_pos;
			float line_length = glm::length(direction);
			if (line_length < 1.f) continue;
			
			float line_angle = atan2(direction.y, direction.x);
			vec2 line_center = (gun_world_pos + end_point) * 0.5f;
			
			// Create line vertices (as a thin quad)
			float half_width = SniperMode::AIMING_LINE_WIDTH / 2.f;
			float half_length = line_length / 2.f;
			
			// Perpendicular direction for line width
			vec2 perp = { -sinf(line_angle), cosf(line_angle) };
			
			std::vector<ColoredVertex> vertices;
			std::vector<uint16_t> indices;
			vertices.reserve(4);
			indices.reserve(6);
			
			// Four corners of the line quad
			vec2 p0 = gun_world_pos + perp * half_width;
			vec2 p1 = gun_world_pos - perp * half_width;
			vec2 p2 = end_point - perp * half_width;
			vec2 p3 = end_point + perp * half_width;
			
			vertices.push_back({{p0.x, p0.y, 0.f}, line_color});
			vertices.push_back({{p1.x, p1.y, 0.f}, line_color});
			vertices.push_back({{p2.x, p2.y, 0.f}, line_color});
			vertices.push_back({{p3.x, p3.y, 0.f}, line_color});
			
			// Two triangles forming a quad
			indices.push_back(0);
			indices.push_back(1);
			indices.push_back(2);
			indices.push_back(0);
			indices.push_back(2);
			indices.push_back(3);
			
			GLuint temp_vbo, temp_ibo;
			glGenBuffers(1, &temp_vbo);
			glGenBuffers(1, &temp_ibo);
			glBindBuffer(GL_ARRAY_BUFFER, temp_vbo);
			glBufferData(GL_ARRAY_BUFFER, sizeof(ColoredVertex) * vertices.size(), vertices.data(), GL_DYNAMIC_DRAW);
			glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, temp_ibo);
			glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(uint16_t) * indices.size(), indices.data(), GL_DYNAMIC_DRAW);
			
			GLint in_position_loc = glGetAttribLocation(program, "in_position");
			GLint in_color_loc = glGetAttribLocation(program, "in_color");
			glEnableVertexAttribArray(in_position_loc);
			glVertexAttribPointer(in_position_loc, 3, GL_FLOAT, GL_FALSE, sizeof(ColoredVertex), (void*)0);
			glEnableVertexAttribArray(in_color_loc);
			glVertexAttribPointer(in_color_loc, 3, GL_FLOAT, GL_FALSE, sizeof(ColoredVertex), (void*)sizeof(vec3));
			
			Transform t;
			GLint transform_loc = glGetUniformLocation(program, "transform");
			GLint projection_loc = glGetUniformLocation(program, "projection");
			glUniformMatrix3fv(transform_loc, 1, GL_FALSE, (float*)&t.mat);
			glUniformMatrix3fv(projection_loc, 1, GL_FALSE, (float*)&projection);
			
			GLint light_up_uloc = glGetUniformLocation(program, "light_up");
			if (light_up_uloc >= 0) {
				glUniform1i(light_up_uloc, 0);
			}
			
			glDrawElements(GL_TRIANGLES, (GLsizei)indices.size(), GL_UNSIGNED_SHORT, nullptr);
			
			glDeleteBuffers(1, &temp_vbo);
			glDeleteBuffers(1, &temp_ibo);
		}
	}
}


// Render our game world
// http://www.opengl-tutorial.org/intermediate-tutorials/tutorial-14-render-to-texture/
void RenderSystem::draw()
{
	// Getting size of window
	int w, h;
	glfwGetFramebufferSize(window, &w, &h); // Note, this will be 2x the resolution given to glfwCreateWindow on retina displays

	// First render to the custom framebuffer
	glBindFramebuffer(GL_FRAMEBUFFER, frame_buffer);
	gl_has_errors();
	// Clearing backbuffer
	glViewport(0, 0, w, h);
	glDepthRange(0.00001, 10);
	glClearColor(0.f, 0.f, 0.f, 1.0);
	glClearDepth(10.f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glDisable(GL_DEPTH_TEST); // native OpenGL does not work with a depth buffer
							  // and alpha blending, one would have to sort
							  // sprites back to front
	gl_has_errors();
	mat3 projection_2D = createProjectionMatrix();
	
	// Sort entities by render layer (lower layer values render first, higher values render last)
	std::vector<Entity> sorted_entities;
	sorted_entities.reserve(registry.renderRequests.entities.size());
	
	for (Entity entity : registry.renderRequests.entities) {
		if (registry.motions.has(entity)) {
			sorted_entities.push_back(entity);
		}
	}
	
	// Sort by layer: entities without RenderLayer component default to layer 0
	std::sort(sorted_entities.begin(), sorted_entities.end(), [](Entity a, Entity b) {
		int layer_a = registry.renderLayers.has(a) ? registry.renderLayers.get(a).layer : 0;
		int layer_b = registry.renderLayers.has(b) ? registry.renderLayers.get(b).layer : 0;
		return layer_a < layer_b;
	});
	
	// Draw all textured meshes that have a position and size component
	for (Entity entity : sorted_entities)
	{
			
		const RenderRequest& render_request = registry.renderRequests.get(entity);
		
		// Handle text entities separately
		if (render_request.used_effect == EFFECT_ASSET_ID::TEXT) {
			drawText(entity, projection_2D);
		} else if (render_request.used_effect == EFFECT_ASSET_ID::PARTICLE) {
			drawParticleEmitter(entity, projection_2D);
		} else {
			// Note, its not very efficient to access elements indirectly via the entity
			// albeit iterating through all Sprites in sequence. A good point to optimize
			drawTexturedMesh(entity, projection_2D);
		}
	}

	// Truely render to the screen
	drawToScreen();

	double mx, my;
	glfwGetCursorPos(window, &mx, &my);
	
	// Draw sniper aiming lines (before reticle, reticle is on top)
	drawSniperAimingLines(projection_2D);
	
	drawReticle({mx, my}, projection_2D);

	// flicker-free display with a double buffer
	glfwSwapBuffers(window);
	gl_has_errors();
}

void RenderSystem::update_time(float elapsed_ms)
{
	game_time += elapsed_ms / 1000.f;

	const float recover_distance = GameConfig::RETICLE_SPREAD_RECOVER_RATE * (elapsed_ms / 1000.f);
	reticle_distance_from_center = std::max(
		GameConfig::DISTANCE_FROM_CENTER,
		reticle_distance_from_center - recover_distance);
}

void RenderSystem::notifyReticleShot()
{
	reticle_distance_from_center = std::min(
		GameConfig::RETICLE_SPREAD_MAX_DISTANCE,
		reticle_distance_from_center + GameConfig::RETICLE_SPREAD_SHOT_INCREASE);
}

mat3 RenderSystem::createProjectionMatrix()
{
	// Fake projection matrix, scales with respect to window coordinates
	float left = 0.f;
	float top = 0.f;

	gl_has_errors();
	float right = (float) window_width_px;
	float bottom = (float) window_height_px;

	float sx = 2.f / (right - left);
	float sy = 2.f / (top - bottom);
	float tx = -(right + left) / (right - left);
	float ty = -(top + bottom) / (top - bottom);
	return {{sx, 0.f, 0.f}, {0.f, sy, 0.f}, {tx, ty, 1.f}};
}
