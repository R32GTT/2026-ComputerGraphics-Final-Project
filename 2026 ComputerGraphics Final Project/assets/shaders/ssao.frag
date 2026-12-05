#version 330 core

in vec2 vTexCoord;

uniform sampler2D gDepth;
uniform sampler2D gNormal;
uniform sampler2D uNoise;
uniform vec3 uKernel[16];
uniform mat4 uView;
uniform mat4 uProjection;
uniform mat4 uInverseProjection;
uniform vec2 uNoiseScale;
uniform float uRadius;
uniform float uBias;
uniform float uFadeDistance;

out float FragAo;

vec3 ViewPosition(vec2 uv)
{
    float d = texture(gDepth, uv).r;
    vec4 v = uInverseProjection * vec4(uv * 2.0 - 1.0, d * 2.0 - 1.0, 1.0);
    return v.xyz / v.w;
}

void main()
{
    if (texture(gDepth, vTexCoord).r >= 1.0) { FragAo = 1.0; return; }

    vec3 P = ViewPosition(vTexCoord);
    float distance = -P.z;
    if (distance > uFadeDistance) { FragAo = 1.0; return; }

    vec3 N = normalize(mat3(uView) * texture(gNormal, vTexCoord).xyz);

    vec3 randomVec = normalize(texture(uNoise, vTexCoord * uNoiseScale).xyz);
    vec3 T = normalize(randomVec - N * dot(randomVec, N));
    vec3 B = cross(N, T);
    mat3 TBN = mat3(T, B, N);

    float occlusion = 0.0;
    for (int i = 0; i < 16; ++i)
    {
        vec3 S = P + TBN * uKernel[i] * uRadius;

        vec4 clip = uProjection * vec4(S, 1.0);
        vec2 uv = clip.xy / clip.w * 0.5 + 0.5;
        float sceneZ = ViewPosition(uv).z;

        float rangeCheck = smoothstep(0.0, 1.0, uRadius / abs(P.z - sceneZ));
        occlusion += (sceneZ >= S.z + uBias ? 1.0 : 0.0) * rangeCheck;
    }

    float ao = 1.0 - occlusion / 16.0;
    ao = mix(ao, 1.0, smoothstep(uFadeDistance * 0.5, uFadeDistance, distance));
    FragAo = ao;
}
