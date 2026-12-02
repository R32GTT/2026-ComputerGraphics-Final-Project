#pragma once

#include "Framebuffer.h"
#include "Shader.h"

class Bloom
{
public:
    Bloom() = default;
    ~Bloom();

    Bloom(const Bloom&) = delete;
    Bloom& operator=(const Bloom&) = delete;

    void Initialize(int width, int height);
    void Resize(int width, int height);

    // Consumes the scene HDR color and writes the tonemapped result to the default framebuffer.
    void Apply(GLuint sceneColorTexture, int outputWidth, int outputHeight);

    void SetThreshold(float threshold) { m_threshold = threshold; }
    void SetStrength(float strength) { m_strength = strength; }
    void SetExposure(float exposure) { m_exposure = exposure; }

private:
    void DrawFullscreen() const;
    void RenderBrightPass(GLuint sceneColorTexture);
    void RenderBlur(GLuint sourceTexture, const Framebuffer& destination, bool horizontal);
    void RenderComposite(GLuint sceneColorTexture, GLuint bloomTexture, int outputWidth, int outputHeight);

    Shader m_brightShader;
    Shader m_blurShader;
    Shader m_compositeShader;
    Framebuffer m_ping;
    Framebuffer m_pong;
    GLuint m_emptyVertexArray = 0;

    int m_width = 0;
    int m_height = 0;
    float m_threshold = 1.0f;
    float m_strength = 0.8f;
    float m_exposure = 1.0f;
    int m_blurIterations = 3;
};
