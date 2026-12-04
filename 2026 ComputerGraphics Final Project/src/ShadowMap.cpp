#include "ShadowMap.h"

#include <sstream>
#include <stdexcept>
#include <glm/gtc/matrix_transform.hpp>

ShadowMap::~ShadowMap()
{
    Release();
}

void ShadowMap::Create(int size)
{
    if (size <= 0)
    {
        throw std::runtime_error("ShadowMap size must be positive.");
    }

    Release();

    m_size = size;

    glGenFramebuffers(1, &m_framebuffer);
    glBindFramebuffer(GL_FRAMEBUFFER, m_framebuffer);

    glGenTextures(1, &m_depth);
    glBindTexture(GL_TEXTURE_2D, m_depth);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, size, size, 0,
                 GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
    const float border[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
    glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, border);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, m_depth, 0);

    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);

    const GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    if (status != GL_FRAMEBUFFER_COMPLETE)
    {
        std::ostringstream message;
        message << "ShadowMap is incomplete. Status: 0x" << std::hex << status;
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        throw std::runtime_error(message.str());
    }

    glBindTexture(GL_TEXTURE_2D, 0);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void ShadowMap::Bind() const
{
    glBindFramebuffer(GL_FRAMEBUFFER, m_framebuffer);
}

void ShadowMap::UpdateMatrix(const glm::vec3& center, const glm::vec3& lightDirection)
{
    if (m_size <= 0)
    {
        return;
    }

    const glm::vec3 eye = center + glm::normalize(lightDirection) * kDistance;
    const glm::mat4 view = glm::lookAt(eye, center, glm::vec3(0.0f, 1.0f, 0.0f));
    glm::mat4 projection = glm::ortho(
        -kHalfExtent, kHalfExtent,
        -kHalfExtent, kHalfExtent,
        1.0f, kDistance * 2.0f);

    const glm::vec4 originClip = projection * view * glm::vec4(0.0f, 0.0f, 0.0f, 1.0f);
    const glm::vec2 originTexels = glm::vec2(originClip) * (m_size * 0.5f);
    const glm::vec2 offset = (glm::round(originTexels) - originTexels) * (2.0f / m_size);
    projection[3][0] += offset.x;
    projection[3][1] += offset.y;

    m_lightViewProjection = projection * view;
}

void ShadowMap::Release()
{
    if (m_depth != 0)
    {
        glDeleteTextures(1, &m_depth);
        m_depth = 0;
    }
    if (m_framebuffer != 0)
    {
        glDeleteFramebuffers(1, &m_framebuffer);
        m_framebuffer = 0;
    }
    m_size = 0;
}