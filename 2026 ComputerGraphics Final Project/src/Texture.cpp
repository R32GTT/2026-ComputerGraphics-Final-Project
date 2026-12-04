#include "Texture.h"

#include <iostream>

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

Texture::~Texture()
{
    Release();
}

Texture::Texture(Texture&& other) noexcept
    : m_id(other.m_id)
{
    other.m_id = 0;
}

Texture& Texture::operator=(Texture&& other) noexcept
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

std::shared_ptr<Texture> Texture::CreateFromPixels(
    const unsigned char* pixels,
    int width,
    int height,
    bool srgb,
    const char* debugName)
{
    if (pixels == nullptr || width <= 0 || height <= 0)
    {
        return nullptr;
    }

    GLuint id = 0;
    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    const GLint internalFormat = srgb ? GL_SRGB8_ALPHA8 : GL_RGBA8;
    glTexImage2D(
        GL_TEXTURE_2D,
        0,
        internalFormat,
        width,
        height,
        0,
        GL_RGBA,
        GL_UNSIGNED_BYTE,
        pixels);
    glGenerateMipmap(GL_TEXTURE_2D);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

    glBindTexture(GL_TEXTURE_2D, 0);

    std::cout << "[Texture] " << debugName << " (" << width << 'x' << height << ")\n";
    return std::shared_ptr<Texture>(new Texture(id));
}

std::shared_ptr<Texture> Texture::LoadFromFile(const std::filesystem::path& path, bool srgb)
{
    int width = 0;
    int height = 0;
    int channels = 0;
    unsigned char* pixels = stbi_load(path.string().c_str(), &width, &height, &channels, 4);
    if (pixels == nullptr)
    {
        std::cerr << "[Texture] Failed to load " << path.string()
                  << ": " << stbi_failure_reason() << '\n';
        return nullptr;
    }

    std::shared_ptr<Texture> texture =
        CreateFromPixels(pixels, width, height, srgb, path.string().c_str());
    stbi_image_free(pixels);
    return texture;
}

std::shared_ptr<Texture> Texture::LoadFromMemory(
    const unsigned char* data,
    int byteCount,
    bool srgb)
{
    int width = 0;
    int height = 0;
    int channels = 0;
    unsigned char* pixels = stbi_load_from_memory(data, byteCount, &width, &height, &channels, 4);
    if (pixels == nullptr)
    {
        std::cerr << "[Texture] Failed to decode embedded texture: "
                  << stbi_failure_reason() << '\n';
        return nullptr;
    }

    std::shared_ptr<Texture> texture = CreateFromPixels(pixels, width, height, srgb, "embedded");
    stbi_image_free(pixels);
    return texture;
}

void Texture::Bind(GLuint unit) const
{
    glActiveTexture(GL_TEXTURE0 + unit);
    glBindTexture(GL_TEXTURE_2D, m_id);
}

void Texture::Release()
{
    if (m_id != 0)
    {
        glDeleteTextures(1, &m_id);
        m_id = 0;
    }
}
