#include "Bloom.h"

#include "Assets.h"

#include <algorithm>
#include <iostream>
#include <stdexcept>

Bloom::~Bloom()
{
    if (m_emptyVertexArray != 0)
    {
        glDeleteVertexArrays(1, &m_emptyVertexArray);
        m_emptyVertexArray = 0;
    }
}

void Bloom::Initialize(int width, int height)
{
    m_brightShader.LoadFromFiles(
        Assets::Get("shaders/fullscreen.vert").string(),
        Assets::Get("shaders/bloom_bright.frag").string());
    m_blurShader.LoadFromFiles(
        Assets::Get("shaders/fullscreen.vert").string(),
        Assets::Get("shaders/bloom_blur.frag").string());
    m_compositeShader.LoadFromFiles(
        Assets::Get("shaders/fullscreen.vert").string(),
        Assets::Get("shaders/composite.frag").string());

    glGenVertexArrays(1, &m_emptyVertexArray);

    Resize(width, height);
}

void Bloom::Resize(int width, int height)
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
    m_ping.EnsureSize(m_width, m_height);
    m_pong.EnsureSize(m_width, m_height);

    std::cout << "[Bloom] Target: " << m_width << 'x' << m_height << '\n';
}

void Bloom::Apply(GLuint sceneColorTexture, int outputWidth, int outputHeight)
{
    if (m_emptyVertexArray == 0 || !m_ping.IsValid() || !m_pong.IsValid() ||
        outputWidth <= 0 || outputHeight <= 0)
    {
        return;
    }

    const GLboolean depthWasEnabled = glIsEnabled(GL_DEPTH_TEST);
    const GLboolean blendWasEnabled = glIsEnabled(GL_BLEND);
    const GLboolean cullWasEnabled = glIsEnabled(GL_CULL_FACE);

    glDisable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
    glDisable(GL_CULL_FACE);

    RenderBrightPass(sceneColorTexture);

    for (int iteration = 0; iteration < m_blurIterations; ++iteration)
    {
        RenderBlur(m_ping.ColorTexture(), m_pong, true);
        RenderBlur(m_pong.ColorTexture(), m_ping, false);
    }

    RenderComposite(sceneColorTexture, m_ping.ColorTexture(), outputWidth, outputHeight);

    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, 0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, 0);
    glBindVertexArray(0);

    if (cullWasEnabled)
    {
        glEnable(GL_CULL_FACE);
    }
    if (blendWasEnabled)
    {
        glEnable(GL_BLEND);
    }
    if (depthWasEnabled)
    {
        glEnable(GL_DEPTH_TEST);
    }
}

void Bloom::DrawFullscreen() const
{
    glBindVertexArray(m_emptyVertexArray);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glBindVertexArray(0);
}

void Bloom::RenderBrightPass(GLuint sceneColorTexture)
{
    m_ping.Bind();
    glViewport(0, 0, m_width, m_height);

    m_brightShader.Bind();
    m_brightShader.SetInt("uSceneTexture", 0);
    m_brightShader.SetFloat("uThreshold", m_threshold);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, sceneColorTexture);
    DrawFullscreen();
}

void Bloom::RenderBlur(GLuint sourceTexture, const Framebuffer& destination, bool horizontal)
{
    destination.Bind();
    glViewport(0, 0, m_width, m_height);

    m_blurShader.Bind();
    m_blurShader.SetInt("uImage", 0);
    m_blurShader.SetVec2(
        "uTexelSize",
        glm::vec2(1.0f / static_cast<float>(m_width), 1.0f / static_cast<float>(m_height)));
    m_blurShader.SetBool("uHorizontal", horizontal);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, sourceTexture);
    DrawFullscreen();
}

void Bloom::RenderComposite(
    GLuint sceneColorTexture,
    GLuint bloomTexture,
    int outputWidth,
    int outputHeight)
{
    Framebuffer::BindDefault();
    glViewport(0, 0, outputWidth, outputHeight);

    m_compositeShader.Bind();
    m_compositeShader.SetInt("uSceneTexture", 0);
    m_compositeShader.SetInt("uBloomTexture", 1);
    m_compositeShader.SetFloat("uBloomStrength", m_strength);
    m_compositeShader.SetFloat("uExposure", m_exposure);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, sceneColorTexture);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, bloomTexture);

    DrawFullscreen();
}
