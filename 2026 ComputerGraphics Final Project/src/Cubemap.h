#pragma once

#include "GL.h"

#include <filesystem>
#include <memory>

class Cubemap
{
public:
    Cubemap() = default;
    ~Cubemap();

    Cubemap(const Cubemap&) = delete;
    Cubemap& operator=(const Cubemap&) = delete;
    Cubemap(Cubemap&& other) noexcept;
    Cubemap& operator=(Cubemap&& other) noexcept;

    static std::shared_ptr<Cubemap> LoadFromFiles(
        const std::filesystem::path& positiveX,
        const std::filesystem::path& negativeX,
        const std::filesystem::path& positiveY,
        const std::filesystem::path& negativeY,
        const std::filesystem::path& positiveZ,
        const std::filesystem::path& negativeZ,
        bool srgb = true);

    void Bind(GLuint unit = 0) const;
    GLuint Id() const { return m_id; }
    bool IsValid() const { return m_id != 0; }

private:
    explicit Cubemap(GLuint id)
        : m_id(id)
    {
    }

    void Release();

    GLuint m_id = 0;
};
