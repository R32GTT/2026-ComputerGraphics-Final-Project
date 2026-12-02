#version 330 core

in vec4 vColor;

out vec4 FragColor;

void main()
{
    vec2 centered = gl_PointCoord * 2.0 - 1.0;
    float radiusSquared = dot(centered, centered);
    if (radiusSquared > 1.0)
    {
        discard;
    }

    float softEdge = 1.0 - radiusSquared;
    FragColor = vec4(vColor.rgb, vColor.a * softEdge * softEdge);
}
