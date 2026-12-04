#version 330 core

in vec3 vWorldPosition;
in vec3 vNormal;
in vec3 vColor;

uniform vec3 uBaseColor;
uniform vec3 uEmissive;
uniform float uMetallic;
uniform float uRoughness;
uniform bool uUseLighting;

layout (location = 0) out vec4 gAlbedo; 
layout (location = 1) out vec4 gNormal;
layout (location = 2) out vec4 gEmissive;

void main()
{
    gAlbedo = vec4(uBaseColor * vColor, uMetallic);
    gNormal = vec4(normalize(vNormal), uRoughness); 
    gEmissive = vec4(uEmissive, uUseLighting ? 1.0 : 0.0);
}
