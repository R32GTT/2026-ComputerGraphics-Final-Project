#pragma once

#include "GL.h"

class Gbuffer
{
public:
    Gbuffer() = default;
    ~Gbuffer();

    Gbuffer(const Gbuffer&) = delete;
    Gbuffer& operator=(const Gbuffer&) = delete;

    void Create(int width, int height);
    void EnsureSize(int width, int height);
    void Bind() const;

    GLuint Handle() const { return m_framebuffer; }
    GLuint AlbedoTexture() const { return m_albedo;}
    GLuint NormalTexture() const { return m_normal;}
    GLuint EmissiveTexture() const { return m_emissive;}
    GLuint DepthTexture() const { return m_depth;}
    int Width() const { return m_width; }
    int Height() const { return m_height; }
    bool IsValid() const { return m_framebuffer != 0; }

private:
    void Release();

    GLuint m_framebuffer = 0;
    GLuint m_albedo = 0;
    GLuint m_normal = 0;
    GLuint m_emissive = 0;
    GLuint m_depth = 0;
    int m_width = 0;
    int m_height = 0;
};
