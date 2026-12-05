#version 330 core

in vec2 vTexCoord;

uniform sampler2D gAlbedo;
uniform sampler2D gNormal;
uniform sampler2D gEmissive;
uniform sampler2D gDepth; 
uniform sampler2D gShadowMap;
uniform sampler2D gAo;

uniform mat4 uInverseViewProjection;
uniform mat4 uLightViewProjection;
uniform vec3 uCameraPosition;
uniform vec3 uLightDirection;
uniform vec3 uFogColor;
uniform float uFogDensity;
uniform float uSunIntensity;
uniform float uShadowNormalOffset;
uniform int uDebugView;

out vec4 FragColor;

vec3 ReconstructWorldPosition(vec2 uv, float depth)
{
    vec4 clip = vec4(uv * 2.0 - 1.0, depth * 2.0 - 1.0, 1.0);
    vec4 world = uInverseViewProjection * clip;
    return world.xyz / world.w;
}

const float PI = 3.14159265359;

float DistributionGGX(float NdotH, float roughness)
{
    float a  = roughness * roughness;
    float a2 = a * a;
    float d  = NdotH * NdotH * (a2 - 1.0) + 1.0;
    return a2 / (PI * d * d);
}

float GeometrySchlickGGX(float NdotX, float roughness)
{
    float r = roughness + 1.0;
    float k = (r * r) / 8.0;
    return NdotX / (NdotX * (1.0 - k) + k);
}
float GeometrySmith(float NdotV, float NdotL, float roughness)
{
    return GeometrySchlickGGX(NdotV, roughness) * GeometrySchlickGGX(NdotL, roughness);
}

float ComputeShadow(vec3 worldPosition, vec3 N, vec3 L)
{
    vec3 p = worldPosition + N * uShadowNormalOffset;
    vec4 lightClip = uLightViewProjection * vec4(p, 1.0);
    vec3 uvz = lightClip.xyz / lightClip.w * 0.5 + 0.5;
    if (uvz.z > 1.0) return 1.0;

    float bias = 0.00005;
    vec2 texel = 1.0 / vec2(textureSize(gShadowMap, 0));
    float lit = 0.0;
    for (int x = -1; x <= 1; ++x)
    for (int y = -1; y <= 1; ++y)
    {
        float closest = texture(gShadowMap, uvz.xy + vec2(x, y) * texel).r;
        lit += (uvz.z - bias > closest) ? 0.0 : 1.0;
    }
    return lit / 9.0;
}

vec3 FresnelSchlick(float cosTheta, vec3 F0)
{
    return F0 + (1.0 - F0) * pow(clamp(1.0 - cosTheta, 0.0, 1.0), 5.0);
}
vec3 FresnelSchlickRoughness(float cosTheta, vec3 F0, float roughness)
{
    return F0 + (max(vec3(1.0 - roughness), F0) - F0) * pow(clamp(1.0 - cosTheta, 0.0, 1.0), 5.0);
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

    vec3 baseColor     = albedoSample.rgb;
    float metallic     = albedoSample.a;
    float roughness    = max(normalSample.a, 0.04);
    vec3 normal        = normalize(normalSample.xyz);
    vec3 emissive      = emissiveSample.rgb;
    bool useLighting   = emissiveSample.a > 0.5;
    vec3 worldPosition = ReconstructWorldPosition(vTexCoord, depth);

    if (uDebugView == 1)
    {
        FragColor = vec4(metallic, roughness, 0.0, 1.0);
        return;
    }

    if (uDebugView == 3) { FragColor = vec4(vec3(texture(gAo, vTexCoord).r), 1.0); return; }

    vec3 color = baseColor + emissive;
    if (useLighting)
    {
        vec3 N = normal;
        vec3 V = normalize(uCameraPosition - worldPosition);
        vec3 L = normalize(uLightDirection);
        vec3 H = normalize(V + L);

        float NdotL = max(dot(N, L), 0.0);
        float NdotV = max(dot(N, V), 0.0);
        float NdotH = max(dot(N, H), 0.0);
        float HdotV = max(dot(H, V), 0.0);

        vec3 F0 = mix(vec3(0.04), baseColor, metallic);

        float D = DistributionGGX(NdotH, roughness);
        float G = GeometrySmith(NdotV, NdotL, roughness);
        vec3  F = FresnelSchlick(HdotV, F0);

        vec3 specular = (D * G * F) / (4.0 * NdotV * NdotL + 0.0001);
        vec3 kD = (vec3(1.0) - F) * (1.0 - metallic);
        vec3 diffuse = kD * baseColor / PI;

        vec3 sunRadiance = vec3(1.0, 0.94, 0.82) * uSunIntensity;

        float shadow = ComputeShadow(worldPosition, N, L);
        vec3 direct = (diffuse + specular) * sunRadiance * NdotL * shadow;

        if (uDebugView == 2)
        {
            FragColor = vec4(vec3(shadow), 1.0);
            return;
        }

        vec3 skyAmbient    = vec3(0.16, 0.20, 0.27);
        vec3 groundAmbient = vec3(0.055, 0.060, 0.070);
        vec3 irradiance = mix(groundAmbient, skyAmbient, N.y * 0.5 + 0.5);

        vec3 R = reflect(-V, N);
        vec3 envColor = mix(groundAmbient, skyAmbient, R.y * 0.5 + 0.5);

        vec3 Fa  = FresnelSchlickRoughness(NdotV, F0, roughness);
        vec3 kDa = (vec3(1.0) - Fa) * (1.0 - metallic);
        float ao = texture(gAo, vTexCoord).r;
        vec3 ambient = (kDa * baseColor * irradiance + Fa * envColor * (1.0 - roughness)) * ao;

        color = direct + ambient + emissive;
    }

    float viewDistance = length(worldPosition - uCameraPosition);
    float fogFactor = 1.0 - exp(-pow(viewDistance * uFogDensity, 2.0));
    color = mix(color, uFogColor, clamp(fogFactor, 0.0, 1.0));
    FragColor = vec4(color, 1.0);
}
