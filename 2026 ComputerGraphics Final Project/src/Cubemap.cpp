#include "Cubemap.h"

#include <array>
#include <iostream>
#include <utility>

#include <stb_image.h>

Cubemap::~Cubemap()
{
    Release();
}

Cubemap::Cubemap(Cubemap&& other) noexcept
    : m_id(other.m_id)
{
    other.m_id = 0;
}

Cubemap& Cubemap::operator=(Cubemap&& other) noexcept
{
    if (this == &other)
    {
        return *this;
    }

    Release();
    m_id = other.m_id;
    other.m_id = 0;
    return *this;
}

std::shared_ptr<Cubemap> Cubemap::LoadFromFiles(
    const std::filesystem::path& positiveX,
    const std::filesystem::path& negativeX,
    const std::filesystem::path& positiveY,
    const std::filesystem::path& negativeY,
    const std::filesystem::path& positiveZ,
    const std::filesystem::path& negativeZ,
    bool srgb)
{
    const std::array<std::filesystem::path, 6> paths = {
        positiveX,
        negativeX,
        positiveY,
        negativeY,
        positiveZ,
        negativeZ,
    };

    std::array<unsigned char*, 6> pixels = {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr};
    int width = 0;
    int height = 0;

    for (std::size_t face = 0; face < paths.size(); ++face)
    {
        int faceWidth = 0;
        int faceHeight = 0;
        int channels = 0;
        pixels[face] = stbi_load(
            paths[face].string().c_str(),
            &faceWidth,
            &faceHeight,
            &channels,
            4);

        if (pixels[face] == nullptr)
        {
            std::cerr << "[Cubemap] Failed to load " << paths[face].string()
                      << ": " << stbi_failure_reason() << '\n';
            for (unsigned char* loaded : pixels)
            {
                if (loaded != nullptr)
                {
                    stbi_image_free(loaded);
                }
            }
            return nullptr;
        }

        if (face == 0)
        {
            width = faceWidth;
            height = faceHeight;
        }
        else if (faceWidth != width || faceHeight != height)
        {
            std::cerr << "[Cubemap] Face size mismatch at " << paths[face].string()
                      << " (" << faceWidth << 'x' << faceHeight
                      << " vs " << width << 'x' << height << ")\n";
            for (unsigned char* loaded : pixels)
            {
                if (loaded != nullptr)
                {
                    stbi_image_free(loaded);
                }
            }
            return nullptr;
        }
    }

    if (width <= 0 || height <= 0 || width != height)
    {
        std::cerr << "[Cubemap] Faces must be square, got "
                  << width << 'x' << height << '\n';
        for (unsigned char* loaded : pixels)
        {
            if (loaded != nullptr)
            {
                stbi_image_free(loaded);
            }
        }
        return nullptr;
    }

    GLuint id = 0;
    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_CUBE_MAP, id);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    const GLint internalFormat = srgb ? GL_SRGB8_ALPHA8 : GL_RGBA8;
    for (std::size_t face = 0; face < pixels.size(); ++face)
    {
        glTexImage2D(
            GL_TEXTURE_CUBE_MAP_POSITIVE_X + static_cast<GLenum>(face),
            0,
            internalFormat,
            width,
            height,
            0,
            GL_RGBA,
            GL_UNSIGNED_BYTE,
            pixels[face]);
        stbi_image_free(pixels[face]);
    }

    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
    glGenerateMipmap(GL_TEXTURE_CUBE_MAP);

    glBindTexture(GL_TEXTURE_CUBE_MAP, 0);

    std::cout << "[Cubemap] Loaded " << width << 'x' << height << " x6\n";
    return std::shared_ptr<Cubemap>(new Cubemap(id));
}

void Cubemap::Bind(GLuint unit) const
{
    glActiveTexture(GL_TEXTURE0 + unit);
    glBindTexture(GL_TEXTURE_CUBE_MAP, m_id);
}

void Cubemap::Release()
{
    if (m_id != 0)
    {
        glDeleteTextures(1, &m_id);
        m_id = 0;
    }
}
