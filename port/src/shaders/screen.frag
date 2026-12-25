#version 450

// The VGA's picture: a colour number for each pixel, looked up in the palette. The pixels keep their sharp
// edges; only a pixel of the window that lies across an edge gets a mix, so that they look equally wide
// at any size of the window.

layout(set = 2, binding = 0) uniform sampler2D u_screen;
layout(set = 2, binding = 1) uniform sampler2D u_palette;

layout(location = 0) in vec2 v_position;
layout(location = 0) out vec4 o_colour;

vec3 pixel(ivec2 at)
{
    at = clamp(at, ivec2(0), textureSize(u_screen, 0) - 1);
    int number = int(texelFetch(u_screen, at, 0).r * 255.0 + 0.5);
    return texelFetch(u_palette, ivec2(number, 0), 0).rgb;
}

void main()
{
    vec2 at = v_position * vec2(textureSize(u_screen, 0));
    vec2 size = fwidth(at);
    vec2 corner = floor(at - 0.5);
    vec2 part = clamp((at - corner - 1.0) / size + 0.5, 0.0, 1.0);
    ivec2 i = ivec2(corner);
    vec3 above = mix(pixel(i), pixel(i + ivec2(1, 0)), part.x);
    vec3 below = mix(pixel(i + ivec2(0, 1)), pixel(i + ivec2(1, 1)), part.x);
    o_colour = vec4(mix(above, below, part.y), 1.0);
}
