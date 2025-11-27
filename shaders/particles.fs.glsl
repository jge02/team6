#version 330

in vec2 v_uv;
in vec4 v_color;

out vec4 color;

uniform float u_time;

void main()
{
	vec2 centered = v_uv - vec2(0.5);
	float dist = length(centered) * 2.0;
	float base_alpha = smoothstep(1.0, 0.0, dist);
	float flicker = 0.85 + 0.15 * sin(u_time * 10.0 + centered.x * 20.0 + centered.y * 12.0);
	color = vec4(v_color.rgb, v_color.a * base_alpha * flicker);
	if (color.a <= 0.01)
		discard;
}
