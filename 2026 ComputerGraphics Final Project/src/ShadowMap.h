#pragma once

#include "GL.h"
#include <glm/glm.hpp>

class ShadowMap
{
public:
    ShadowMap() = default;
    ~ShadowMap();
    ShadowMap(const ShadowMap&) = delete;
    ShadowMap& operator=(const ShadowMap&) = delete;

    void Create(int size);
    void Bind() const;
    void UpdateMatrix(const glm::vec3& center, const glm::vec3& lightDirection);
    
    GLuint DepthTexture() const { return m_depth; }
    int Size() const { return m_size; }
    const glm::mat4& LightViewProjection() const { return m_lightViewProjection; }
    float TexelWorldSize() const { return 2.0f * kHalfExtent / m_size; }

    static constexpr float kHalfExtent = 300.0f;
    static constexpr float kDistance = 1500.0f; 

private:
    void Release();
    GLuint m_framebuffer = 0, m_depth = 0;
    int m_size = 0;
    glm::mat4 m_lightViewProjection{1.0f};
};
