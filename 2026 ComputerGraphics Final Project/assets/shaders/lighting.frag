#version 330 core

in vec2 vTexCoord;

uniform sampler2D gAlbedo;
uniform sampler2D gNormal;
uniform sampler2D gEmissive;
uniform sampler2D gDepth; 

uniform mat4 uInverseViewProjection;
uniform vec3 uCameraPosition;
uniform vec3 uLightDirection;
uniform vec3 uFogColor;
uniform float uFogDensity;

out vec4 FragColor;

vec3 ReconstructWorldPosition(vec2 uv, float depth)
{
    vec4 clip = vec4(uv * 2.0 - 1.0, depth * 2.0 - 1.0, 1.0);
    vec4 world = uInverseViewProjection * clip;
    return world.xyz / world.w;
}

void main()
{
    float depth = texture(gDepth, vTexCoord).r;
    if (depth >= 1.0)
    {
        FragColor = vec4(uFogColor, 1.0);   // 아무것도 안 그려진 픽셀은 하늘
        return;
    }

    vec4 albedoSample   = texture(gAlbedo, vTexCoord);
    vec4 normalSample   = texture(gNormal, vTexCoord);
    vec4 emissiveSample = texture(gEmissive, vTexCoord);

    vec3 baseColor         = albedoSample.rgb;
    float specularStrength = albedoSample.a;
    vec3 normal            = normalize(normalSample.xyz);
    vec3 emissive          = emissiveSample.rgb;
    bool useLighting       = emissiveSample.a > 0.5;
    vec3 worldPosition     = ReconstructWorldPosition(vTexCoord, depth);

    vec3 color = baseColor + emissive;
    if (useLighting)
    {
        vec3 lightDirection = normalize(uLightDirection);
        vec3 viewDirection = normalize(uCameraPosition - worldPosition);
        vec3 halfVector = normalize(lightDirection + viewDirection);

        float diffuseFactor = max(dot(normal, lightDirection), 0.0);
        float specularFactor = pow(max(dot(normal, halfVector), 0.0), 64.0);

        vec3 skyAmbient = vec3(0.16, 0.20, 0.27);
        vec3 groundAmbient = vec3(0.055, 0.060, 0.070);
        float hemisphere = normal.y * 0.5 + 0.5;
        vec3 ambient = mix(groundAmbient, skyAmbient, hemisphere);

        vec3 sunColor = vec3(1.0, 0.94, 0.82);
        vec3 diffuse = baseColor * sunColor * diffuseFactor;
        vec3 specular = vec3(specularStrength) * specularFactor;

        float rim = pow(1.0 - max(dot(normal, viewDirection), 0.0), 3.0);
        color = ambient * baseColor + diffuse + specular + vec3(0.10, 0.22, 0.32) * rim + emissive;
    }

    float viewDistance = length(worldPosition - uCameraPosition);
    float fogFactor = 1.0 - exp(-pow(viewDistance * uFogDensity, 2.0));
    color = mix(color, uFogColor, clamp(fogFactor, 0.0, 1.0));

    FragColor = vec4(color, 1.0);
}
