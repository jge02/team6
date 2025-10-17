#version 330

// Input attributes
in vec3 in_position;
in vec2 in_texcoord;

// Passed to fragment shader
out vec2 texcoord;
out vec2 sampleUv;   // for animation sampling

// Application data
uniform mat3 transform;
uniform mat3 projection;

// these two uniform is for animation
uniform vec2 uUvScale;   // for animation scale
uniform vec2 uUvOffset;  // for animation offset

void main()
{
	texcoord = in_texcoord;
	sampleUv = in_texcoord * uUvScale + uUvOffset; 

	vec3 pos = projection * transform * vec3(in_position.xy, 1.0);
	gl_Position = vec4(pos.xy, in_position.z, 1.0);
}