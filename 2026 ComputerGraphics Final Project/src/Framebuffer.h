#pragma once

#include "GL.h"

class Framebuffer
{
public:
    Framebuffer() = default;
    ~Framebuffer();

    Framebuffer(const Framebuffer&) = delete;
    Framebuffer& operator=(const Framebuffer&) = delete;

    void Create(int width, int height, bool withDepth, GLenum internalFormat = GL_RGBA16F);
    void EnsureSize(int width, int height);
    void Bind() const;
    static void BindDefault();

    GLuint ColorTexture() const { return m_colorTexture; }
    int Width() const { return m_width; }
    int Height() const { return m_height; }
    bool IsValid() const { return m_framebuffer != 0; }

private:
    void Release();

    GLuint m_framebuffer = 0;
    GLuint m_colorTexture = 0;
    GLuint m_depthRenderbuffer = 0;
    int m_width = 0;
    int m_height = 0;
    bool m_withDepth = false;
    GLenum m_internalFormat = GL_RGBA16F;
};
