#pragma once

#include "GL.h"

#include <glm/glm.hpp>

#include <cstdint>
#include <vector>

struct Vertex
{
    glm::vec3 position{0.0f};
    glm::vec3 normal{0.0f, 1.0f, 0.0f};
    glm::vec3 color{1.0f};
    glm::vec2 texCoord{0.0f};
};

class Mesh
{
public:
    Mesh() = default;
    Mesh(std::vector<Vertex> vertices, std::vector<std::uint32_t> indices, GLenum drawMode = GL_TRIANGLES);
    ~Mesh();

    Mesh(const Mesh&) = delete;
    Mesh& operator=(const Mesh&) = delete;
    Mesh(Mesh&& other) noexcept;
    Mesh& operator=(Mesh&& other) noexcept;

    void Draw() const;

    static Mesh CreateCube(float size = 2.0f);
    static Mesh CreateGrid(float halfExtent = 40.0f, float spacing = 2.0f);

private:
    void Release();

    GLuint m_vertexArray = 0;
    GLuint m_vertexBuffer = 0;
    GLuint m_indexBuffer = 0;
    GLsizei m_indexCount = 0;
    GLenum m_drawMode = GL_TRIANGLES;
};
