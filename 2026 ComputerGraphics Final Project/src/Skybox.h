#pragma once

#include "Cubemap.h"
#include "GL.h"
#include "Shader.h"

#include <glm/glm.hpp>

#include <memory>

class Skybox
{
public:
    Skybox() = default;
    ~Skybox();

    Skybox(const Skybox&) = delete;
    Skybox& operator=(const Skybox&) = delete;
    Skybox(Skybox&&) = delete;
    Skybox& operator=(Skybox&&) = delete;

    bool Initialize();
    void Render(const glm::mat4& projection, const glm::mat4& view);

    bool IsLoaded() const { return m_cubemap != nullptr && m_vertexArray != 0; }

private:
    void Release();

    Shader m_shader;
    std::shared_ptr<Cubemap> m_cubemap;
    GLuint m_vertexArray = 0;
    GLuint m_vertexBuffer = 0;
};
