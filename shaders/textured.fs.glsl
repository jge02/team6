#version 330

// From vertex shader
in vec2 texcoord;

// Application data
uniform sampler2D sampler0;
uniform vec3 fcolor;
uniform float alpha;  

// Output color
layout(location = 0) out  vec4 color;

void main()
{
	vec4 texColor = texture(sampler0, texcoord);
	color = vec4(fcolor, 1.0) *  texColor;
	color.a *= alpha;
}
