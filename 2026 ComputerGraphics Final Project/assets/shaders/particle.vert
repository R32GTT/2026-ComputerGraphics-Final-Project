#version 330 core

layout (location = 0) in vec3 aPosition;
layout (location = 1) in vec4 aColor;
layout (location = 2) in float aSize;

uniform mat4 uViewProjection;
uniform float uViewportHeight;

out vec4 vColor;

void main()
{
    vec4 clipPosition = uViewProjection * vec4(aPosition, 1.0);

    if (clipPosition.w <= 0.001)
    {
        gl_Position = vec4(0.0, 0.0, 2.0, 1.0);
        gl_PointSize = 1.0;
        vColor = vec4(0.0);
        return;
    }

    gl_Position = clipPosition;
    gl_PointSize = clamp(aSize * uViewportHeight * 0.9 / clipPosition.w, 1.0, 48.0);
    vColor = aColor;
}
