#include "Ssao.h"

#include "Assets.h"

#include <algorithm>
#include <random>
#include <string>
#include <vector>

namespace
{
    constexpr int kKernelSize = 16;
    constexpr float kRadius = 1.0f;
    constexpr float kBias = 0.05f;
    constexpr float kFadeDistance = 250.0f;
}

Ssao::~Ssao()
{
    if (m_noiseTexture != 0)
    {
        glDeleteTextures(1, &m_noiseTexture);
        m_noiseTexture = 0;
    }
    if (m_emptyVertexArray != 0)
    {
        glDeleteVertexArrays(1, &m_emptyVertexArray);
        m_emptyVertexArray = 0;
    }
}

void Ssao::Initialize(int width, int height)
{
    m_ssaoShader.LoadFromFiles(
        Assets::Get("shaders/fullscreen.vert").string(),
        Assets::Get("shaders/ssao.frag").string());
    m_blurShader.LoadFromFiles(
        Assets::Get("shaders/fullscreen.vert").string(),
        Assets::Get("shaders/ssao_blur.frag").string());

    std::mt19937 rng(1234);
    std::uniform_real_distribution<float> rand01(0.0f, 1.0f);

    m_kernel.clear();
    m_kernel.reserve(kKernelSize);
    for (int i = 0; i < kKernelSize; ++i)
    {
        glm::vec3 sample(
            rand01(rng) * 2.0f - 1.0f,
            rand01(rng) * 2.0f - 1.0f,
            rand01(rng));
        sample = glm::normalize(sample) * rand01(rng);

        float scale = static_cast<float>(i) / kKernelSize;
        scale = glm::mix(0.1f, 1.0f, scale * scale);
        m_kernel.push_back(sample * scale);
    }

    std::vector<glm::vec3> noise;
    noise.reserve(16);
    for (int i = 0; i < 16; ++i)
    {
        noise.emplace_back(
            rand01(rng) * 2.0f - 1.0f,
            rand01(rng) * 2.0f - 1.0f,
            0.0f);
    }

    glGenTextures(1, &m_noiseTexture);
    glBindTexture(GL_TEXTURE_2D, m_noiseTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB16F, 4, 4, 0, GL_RGB, GL_FLOAT, noise.data());
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glBindTexture(GL_TEXTURE_2D, 0);

    glGenVertexArrays(1, &m_emptyVertexArray);

    Resize(width, height);
}

void Ssao::Resize(int width, int height)
{
    if (width <= 0 || height <= 0)
    {
        return;
    }

    const int newWidth = std::max(1, width / 2);
    const int newHeight = std::max(1, height / 2);
    if (newWidth == m_width && newHeight == m_height)
    {
        return;
    }

    m_width = newWidth;
    m_height = newHeight;
    m_raw.Create(m_width, m_height, false, GL_R8);
    m_blur.Create(m_width, m_height, false, GL_R8);
}

void Ssao::Compute(const Gbuffer& gbuffer, const glm::mat4& view, const glm::mat4& projection)
{
    if (m_emptyVertexArray == 0 || !m_raw.IsValid() || !m_blur.IsValid() || !gbuffer.IsValid())
    {
        return;
    }

    GLint viewport[4];
    glGetIntegerv(GL_VIEWPORT, viewport);
    const GLboolean depthWasEnabled = glIsEnabled(GL_DEPTH_TEST);
    const GLboolean blendWasEnabled = glIsEnabled(GL_BLEND);
    const GLboolean cullWasEnabled = glIsEnabled(GL_CULL_FACE);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
    glDisable(GL_CULL_FACE);

    glBindVertexArray(m_emptyVertexArray);

    m_raw.Bind();
    glViewport(0, 0, m_width, m_height);

    m_ssaoShader.Bind();
    m_ssaoShader.SetInt("gDepth", 0);
    m_ssaoShader.SetInt("gNormal", 1);
    m_ssaoShader.SetInt("uNoise", 2);
    m_ssaoShader.SetMat4("uView", view);
    m_ssaoShader.SetMat4("uProjection", projection);
    m_ssaoShader.SetMat4("uInverseProjection", glm::inverse(projection));
    m_ssaoShader.SetVec2("uNoiseScale", glm::vec2(m_width, m_height) / 4.0f);
    m_ssaoShader.SetFloat("uRadius", kRadius);
    m_ssaoShader.SetFloat("uBias", kBias);
    m_ssaoShader.SetFloat("uFadeDistance", kFadeDistance);
    for (int i = 0; i < kKernelSize; ++i)
    {
        m_ssaoShader.SetVec3("uKernel[" + std::to_string(i) + "]", m_kernel[i]);
    }

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, gbuffer.DepthTexture());
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, gbuffer.NormalTexture());
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, m_noiseTexture);
    glDrawArrays(GL_TRIANGLES, 0, 3);

    m_blur.Bind();
    m_blurShader.Bind();
    m_blurShader.SetInt("uImage", 0);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, m_raw.ColorTexture());
    glDrawArrays(GL_TRIANGLES, 0, 3);

    for (int i = 2; i >= 0; --i)
    {
        glActiveTexture(GL_TEXTURE0 + i);
        glBindTexture(GL_TEXTURE_2D, 0);
    }
    glBindVertexArray(0);
    Shader::Unbind();

    if (cullWasEnabled)  glEnable(GL_CULL_FACE);
    if (blendWasEnabled) glEnable(GL_BLEND);
    if (depthWasEnabled) glEnable(GL_DEPTH_TEST);
    glViewport(viewport[0], viewport[1], viewport[2], viewport[3]);
}