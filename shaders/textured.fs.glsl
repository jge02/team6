#version 330

// From vertex shader
in vec2 texcoord;
in vec2 sampleUv;   // fro animation

// Application data
uniform sampler2D sampler0;
uniform vec3 fcolor;
uniform float alpha;
uniform int light_up;

// Output color
layout(location = 0) out  vec4 color;

void main()
{
	vec4 texColor = texture(sampler0, sampleUv);
	color = vec4(fcolor, 1.0) *  texColor;
	color.a *= alpha;
	
	// Add light-up glow effect
	if (light_up == 1)
	{
		// Calculate distance from center (texcoord is in 0-1 range)
		vec2 center = vec2(0.5, 0.5);
		float radius = distance(center, texcoord);
		
		// Add yellow glow in the center area
		if (radius < 0.3)
		{
			color.xyz += (0.3 - radius) * 0.8 * vec3(1.0, 1.0, 0.0);
		}
	}
}
