#version 330


in vec2 texcoord;

//Output color
layout(location = 0) out vec4 color;

// Uniforms 
uniform sampler2D sampler0;   // The texture (PNG, etc.)
uniform vec3 fcolor;          // Optional color tint (usually vec3(1.0))
uniform float time;           // Time since start (used for scroll)
uniform float scroll_speed;   // Horizontal scroll speed
uniform float vertical_speed; // Vertical scroll speed (optional)
uniform float horizontal_speed; // Vertical scroll speed (optional)

void main()
{
    // Modify UV coordinates based on time to create a scrolling effect
    vec2 uv = texcoord;
    //uv.x = mod(uv.x + time * scroll_speed, 1.0);   // Horizontal scrolling
    uv.y = mod(uv.y + time * vertical_speed, 1.0); // Vertical scrolling

    // Sample the texture using the scrolled coordinates
    vec4 tex_color = texture(sampler0, uv);

    color = vec4(fcolor, 1.0) * tex_color;
}
