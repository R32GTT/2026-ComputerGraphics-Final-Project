#version 330 core

in vec2 vTexCoord;

uniform sampler2D uSceneTexture;
uniform sampler2D uBloomTexture;
uniform float uBloomStrength;
uniform float uExposure;

out vec4 FragColor;

vec3 acesToneMap(vec3 color)
{
    const float a = 2.51;
    const float b = 0.03;
    const float c = 2.43;
    const float d = 0.59;
    const float e = 0.14;
    return clamp((color * (a * color + b)) / (color * (c * color + d) + e), 0.0, 1.0);
}

void main()
{
    vec3 sceneColor = texture(uSceneTexture, vTexCoord).rgb;
    vec3 bloomColor = texture(uBloomTexture, vTexCoord).rgb;

    vec3 hdrColor = sceneColor + bloomColor * uBloomStrength;
    hdrColor *= uExposure;

    vec3 mapped = acesToneMap(hdrColor);

    float distanceFromCenter = distance(vTexCoord, vec2(0.5));
    float vignette = 1.0 - 0.30 * smoothstep(0.35, 0.95, distanceFromCenter);
    mapped *= vignette;

    vec3 displayColor = pow(max(mapped, vec3(0.0)), vec3(1.0 / 2.2));
    FragColor = vec4(displayColor, 1.0);
}
