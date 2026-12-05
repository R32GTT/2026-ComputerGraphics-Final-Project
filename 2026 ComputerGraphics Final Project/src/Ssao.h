#pragma once

#include <vector>
#include <glm/glm.hpp>
#include "GL.h"
#include "Framebuffer.h"
#include "Gbuffer.h"
#include "Shader.h"

class Ssao
{
public:
    Ssao() = default;
    ~Ssao();

    Ssao(const Ssao&) = delete;
    Ssao& operator=(const Ssao&) = delete;

    void Initialize(int width, int height);
    void Resize(int width, int height);
    void Compute(const Gbuffer& gbuffer, const glm::mat4& view, const glm::mat4& projection);
    GLuint AoTexture() const { return m_blur.ColorTexture(); }

private:
    Shader m_ssaoShader;
    Shader m_blurShader;
    Framebuffer m_raw;
    Framebuffer m_blur;
    std::vector<glm::vec3> m_kernel;
    GLuint m_noiseTexture = 0;
    GLuint m_emptyVertexArray = 0;
    int m_width = 0, m_height = 0; 
};
