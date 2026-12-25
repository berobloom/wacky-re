#version 450

// One triangle that covers the whole viewport; no vertex buffer.

layout(location = 0) out vec2 v_position; // 0 to 1, from the top left

void main()
{
    v_position = vec2((gl_VertexIndex << 1) & 2, gl_VertexIndex & 2);
    gl_Position = vec4(v_position.x * 2.0 - 1.0, 1.0 - v_position.y * 2.0, 0.0, 1.0);
}
