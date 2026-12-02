#version 330 core

out vec2 vTexCoord;

void main()
{
    // Fullscreen triangle without any vertex buffer.
    vec2 position = vec2(float((gl_VertexID << 1) & 2), float(gl_VertexID & 2));
    vTexCoord = position;
    gl_Position = vec4(position * 2.0 - 1.0, 0.0, 1.0);
}
