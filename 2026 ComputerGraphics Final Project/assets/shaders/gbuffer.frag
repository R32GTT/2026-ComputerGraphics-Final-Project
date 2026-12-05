#version 330 core

in vec3 vWorldPosition;
in vec3 vNormal;
in vec3 vColor;
in vec2 vTexCoord;

uniform vec3 uBaseColor;
uniform vec3 uEmissive;
uniform float uMetallic;
uniform float uRoughness;
uniform bool uUseLighting;
uniform sampler2D uAlbedo;
uniform bool uHasAlbedo;

layout (location = 0) out vec4 gAlbedo;
layout (location = 1) out vec4 gNormal;
layout (location = 2) out vec4 gEmissive;

void main()
{
    vec3 baseColor = uBaseColor * vColor;
    if (uHasAlbedo)
    {
        baseColor *= texture(uAlbedo, vTexCoord).rgb;
    }

    gAlbedo = vec4(baseColor, uMetallic);
    gNormal = vec4(normalize(vNormal), uRoughness);
    gEmissive = vec4(uEmissive, uUseLighting ? 1.0 : 0.0);
}
