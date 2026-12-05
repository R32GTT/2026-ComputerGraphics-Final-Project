#include "Gbuffer.h"

#include <sstream>
#include <stdexcept>

Gbuffer::~Gbuffer()
{
    Release();
}
namespace
{
    GLuint CreateAttachment(int w, int h, GLenum internalFormat, GLenum format, GLenum type, GLenum attachment)
    {
        GLuint tex = 0;
        glGenTextures(1, &tex);
        glBindTexture(GL_TEXTURE_2D, tex);
        glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, w, h, 0, format, type, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glFramebufferTexture2D(GL_FRAMEBUFFER, attachment, GL_TEXTURE_2D, tex, 0);
        return tex;
    }
}

void Gbuffer::Create(int width, int height)
{
    if (width <= 0 || height <= 0)
    {
        throw std::runtime_error("Gbuffer size must be positive.");
    }

    Release();

    m_width = width;
    m_height = height;

    glGenFramebuffers(1, &m_framebuffer);
    glBindFramebuffer(GL_FRAMEBUFFER, m_framebuffer);

    m_albedo = CreateAttachment(width, height, GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, GL_COLOR_ATTACHMENT0);
    m_normal = CreateAttachment(width, height, GL_RGBA16F, GL_RGBA, GL_FLOAT, GL_COLOR_ATTACHMENT1);
    m_emissive = CreateAttachment(width, height, GL_RGBA16F, GL_RGBA, GL_FLOAT, GL_COLOR_ATTACHMENT2);
    m_depth = CreateAttachment(width, height, GL_DEPTH_COMPONENT24, GL_DEPTH_COMPONENT, GL_FLOAT, GL_DEPTH_ATTACHMENT);

    const GLenum drawBuffer[3] = { GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1, GL_COLOR_ATTACHMENT2 };
    glDrawBuffers(3, drawBuffer);

    const GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    if (status != GL_FRAMEBUFFER_COMPLETE)
    {
        std::ostringstream message;
        message << "Gbuffer is incomplete. Status: 0x"
                << std::hex << status;
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        throw std::runtime_error(message.str());
    }

    glBindRenderbuffer(GL_RENDERBUFFER, 0);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void Gbuffer::EnsureSize(int width, int height)
{
    if (width <= 0 || height <= 0)
    {
        return;
    }

    if (!IsValid() || width != m_width || height != m_height)
    {
        Create(width, height);
    }
}

void Gbuffer::Bind() const
{
    glBindFramebuffer(GL_FRAMEBUFFER, m_framebuffer);
}

void Gbuffer::Release()
{
    GLuint* textures[] = { &m_albedo, &m_normal, &m_emissive, &m_depth };
    for (GLuint* texture : textures)
    {
        if (*texture != 0)
        {
            glDeleteTextures(1, texture);
            *texture = 0;
        }
    }

    if (m_framebuffer != 0)
    {
        glDeleteFramebuffers(1, &m_framebuffer);
        m_framebuffer = 0;
    }
    m_width = 0;
    m_height = 0;
}
