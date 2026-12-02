#version 330 core

in vec2 vTexCoord;

uniform sampler2D uSceneTexture;
uniform float uThreshold;

out vec4 FragColor;

void main()
{
    vec3 color = texture(uSceneTexture, vTexCoord).rgb;
    float luminance = dot(color, vec3(0.2126, 0.7152, 0.0722));
    float contribution = max(luminance - uThreshold, 0.0) / max(luminance, 0.0001);

    FragColor = vec4(color * contribution, 1.0);
}
