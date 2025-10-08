#version 330

uniform sampler2D screen_texture;
uniform float time;
uniform float darken_screen_factor;

in vec2 texcoord;

layout(location = 0) out vec4 color;
	
vec2 distort(vec2 uv) 
{
<<<<<<< Updated upstream
	float wave_x = sin(uv.x + time * 0.8) * 0.0003;
	float wave_y = cos(uv.y + time * 1.4) * 0.0003;
=======
	float wave_x = 0.001 * sin(time * 0.5 + uv.x);
	float wave_y = 0.001 * cos(time * 0.75 + uv.y);
>>>>>>> Stashed changes

	// Fade out distortion near edges
	float edge_x = smoothstep(0.01, 0.15, uv.x) * smoothstep(0.01, 0.15, 1.0 - uv.x);
	float edge_y = smoothstep(0.01, 0.15, uv.y) * smoothstep(0.01, 0.15, 1.0 - uv.y);
	float edge_fade = edge_x * edge_y;

	vec2 distorted_coord = uv + vec2(wave_x, wave_y) * edge_fade;
	return clamp(distorted_coord, vec2(0.0), vec2(1.0));
}

vec4 color_shift(vec4 in_color) 
{
	vec4 slight_yellow = vec4(0.0, 0.0, 0.0, 0.0);
	vec4 shifted_color = clamp(in_color + slight_yellow, 0.0, 1.0);
	return shifted_color;
}

vec4 fade_color(vec4 in_color) 
{
	if (darken_screen_factor > 0)
		in_color -= darken_screen_factor * vec4(0.8, 0.8, 0.8, 0);
	return in_color;
}

void main()
{
	vec2 coord = distort(texcoord);

    vec4 in_color = texture(screen_texture, coord);
    color = color_shift(in_color);
    color = fade_color(color);
}