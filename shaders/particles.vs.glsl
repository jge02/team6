#version 330

layout (location = 0) in vec3 in_position;
layout (location = 1) in vec2 in_texcoord;

layout (location = 2) in vec2 instance_position;
layout (location = 3) in float instance_size;
layout (location = 4) in float instance_rotation;
layout (location = 5) in vec4 instance_color;

out vec2 v_uv;
out vec4 v_color;

uniform mat3 projection;
uniform float u_time;

void main()
{
	v_uv = in_texcoord;
	v_color = instance_color;

	float c = cos(instance_rotation);
	float s = sin(instance_rotation);
	vec2 scaled = in_position.xy * instance_size;
	vec2 rotated = vec2(
		scaled.x * c - scaled.y * s,
		scaled.x * s + scaled.y * c);
	vec2 world_pos = instance_position + rotated;

	vec3 clip = projection * vec3(world_pos, 1.0);
	gl_Position = vec4(clip.xy, 0.0, 1.0);
}
