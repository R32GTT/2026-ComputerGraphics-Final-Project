#version 330 core

in vec3 vWorldPosition;
in vec3 vNormal;
in vec3 vColor;
in vec2 vTexCoord;

uniform vec3 uBaseColor;
uniform vec3 uEmissive;
uniform vec3 uCameraPosition;
uniform vec3 uLightDirection;
uniform vec3 uFogColor;
uniform float uFogDensity;
uniform float uSpecularStrength;
uniform float uAlpha;
uniform bool uUseLighting;
uniform sampler2D uAlbedo;
uniform bool uHasAlbedo;

out vec4 FragColor;

void main()
{
    // Output is linear HDR. Tone mapping and gamma happen in the composite pass.
    vec3 baseColor = uBaseColor * vColor;
    if (uHasAlbedo)
    {
        baseColor *= texture(uAlbedo, vTexCoord).rgb;
    }
    vec3 color = baseColor + uEmissive;

    if (uUseLighting)
    {
        vec3 normal = normalize(vNormal);
        vec3 lightDirection = normalize(uLightDirection);
        vec3 viewDirection = normalize(uCameraPosition - vWorldPosition);
        vec3 halfVector = normalize(lightDirection + viewDirection);

        float diffuseFactor = max(dot(normal, lightDirection), 0.0);
        float specularFactor = pow(max(dot(normal, halfVector), 0.0), 64.0);

        vec3 skyAmbient = vec3(0.16, 0.20, 0.27);
        vec3 groundAmbient = vec3(0.055, 0.060, 0.070);
        float hemisphere = normal.y * 0.5 + 0.5;
        vec3 ambient = mix(groundAmbient, skyAmbient, hemisphere);

        vec3 sunColor = vec3(1.0, 0.94, 0.82);
        vec3 diffuse = baseColor * sunColor * diffuseFactor;
        vec3 specular = vec3(uSpecularStrength) * specularFactor;

        float rim = pow(1.0 - max(dot(normal, viewDirection), 0.0), 3.0);
        color = ambient * baseColor + diffuse + specular + vec3(0.10, 0.22, 0.32) * rim + uEmissive;
    }

    float viewDistance = length(vWorldPosition - uCameraPosition);
    float fogFactor = 1.0 - exp(-pow(viewDistance * uFogDensity, 2.0));
    color = mix(color, uFogColor, clamp(fogFactor, 0.0, 1.0));

    FragColor = vec4(color, uAlpha);
}
