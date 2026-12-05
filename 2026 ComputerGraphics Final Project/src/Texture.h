#pragma once

#include "GL.h"

#include <filesystem>
#include <memory>

class Texture
{
public:
    Texture() = default;
    ~Texture();

    Texture(const Texture&) = delete;
    Texture& operator=(const Texture&) = delete;
    Texture(Texture&& other) noexcept;
    Texture& operator=(Texture&& other) noexcept;

    static std::shared_ptr<Texture> LoadFromFile(
        const std::filesystem::path& path,
        bool srgb = true);
    static std::shared_ptr<Texture> LoadFromMemory(
        const unsigned char* data,
        int byteCount,
        bool srgb = true);

    void Bind(GLuint unit = 0) const;
    GLuint Id() const { return m_id; }

private:
    explicit Texture(GLuint id)
        : m_id(id)
    {
    }

    static std::shared_ptr<Texture> CreateFromPixels(
        const unsigned char* pixels,
        int width,
        int height,
        bool srgb,
        const char* debugName);

    void Release();

    GLuint m_id = 0;
};
