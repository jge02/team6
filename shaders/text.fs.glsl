#version 330

// From vertex shader
in vec2 texcoord;

// Application data
uniform sampler2D font_atlas;
uniform vec3 text_color;
uniform float alpha;

// Output color
layout(location = 0) out vec4 color;

void main()
{
	// Sample the font atlas and use the red channel as alpha
	float text_alpha = texture(font_atlas, texcoord).r;
	
	// Set the text color with the sampled alpha
	color = vec4(text_color, text_alpha * alpha);
	
	// Discard transparent pixels to avoid writing to depth buffer
	if (color.a < 0.01)
		discard;
}
