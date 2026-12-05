#pragma once
#include "Gbuffer.h"
#include "Shader.h"
#include <glm/glm.hpp>

struct LightingParams
{
    glm::mat4 inverseViewProjection{1.0f};
    glm::mat4 lightViewProjection{1.0f};
    glm::vec3 cameraPosition{0.0f};
    glm::vec3 lightDirection{0.0f, 1.0f, 0.0f};
    glm::vec3 fogColor{0.0f};
    GLuint shadowTexture = 0;
    GLuint aoTexture = 0;
    float shadowNormalOffset = 0.0f;
    float fogDensity = 0.0f;
    float sunIntensity = 3.0f;
    int debugView = 0;
};

class DeferredLighting
{
public:
    DeferredLighting() = default;
    ~DeferredLighting();
    DeferredLighting(const DeferredLighting&) = delete;
    DeferredLighting& operator=(const DeferredLighting&) = delete;

    void Initialize();
    void Apply(const Gbuffer& gbuffer, const LightingParams& params);

private:
    Shader m_shader;
    GLuint m_emptyVertexArray = 0;
};