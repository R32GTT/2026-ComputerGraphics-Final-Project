#include "Mesh.h"

#include <cstddef>
#include <utility>

Mesh::Mesh(std::vector<Vertex> vertices, std::vector<std::uint32_t> indices, GLenum drawMode)
    : m_indexCount(static_cast<GLsizei>(indices.size())),
      m_drawMode(drawMode)
{
    glGenVertexArrays(1, &m_vertexArray);
    glGenBuffers(1, &m_vertexBuffer);
    glGenBuffers(1, &m_indexBuffer);

    glBindVertexArray(m_vertexArray);

    glBindBuffer(GL_ARRAY_BUFFER, m_vertexBuffer);
    glBufferData(
        GL_ARRAY_BUFFER,
        static_cast<GLsizeiptr>(vertices.size() * sizeof(Vertex)),
        vertices.data(),
        GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_indexBuffer);
    glBufferData(
        GL_ELEMENT_ARRAY_BUFFER,
        static_cast<GLsizeiptr>(indices.size() * sizeof(std::uint32_t)),
        indices.data(),
        GL_STATIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(
        0,
        3,
        GL_FLOAT,
        GL_FALSE,
        sizeof(Vertex),
        reinterpret_cast<const void*>(offsetof(Vertex, position)));

    glEnableVertexAttribArray(1);
    glVertexAttribPointer(
        1,
        3,
        GL_FLOAT,
        GL_FALSE,
        sizeof(Vertex),
        reinterpret_cast<const void*>(offsetof(Vertex, normal)));

    glEnableVertexAttribArray(2);
    glVertexAttribPointer(
        2,
        3,
        GL_FLOAT,
        GL_FALSE,
        sizeof(Vertex),
        reinterpret_cast<const void*>(offsetof(Vertex, color)));

    glEnableVertexAttribArray(3);
    glVertexAttribPointer(
        3,
        2,
        GL_FLOAT,
        GL_FALSE,
        sizeof(Vertex),
        reinterpret_cast<const void*>(offsetof(Vertex, texCoord)));

    glBindVertexArray(0);
}

Mesh::~Mesh()
{
    Release();
}

Mesh::Mesh(Mesh&& other) noexcept
{
    *this = std::move(other);
}

Mesh& Mesh::operator=(Mesh&& other) noexcept
{
    if (this == &other)
    {
        return *this;
    }

    Release();
    m_vertexArray = other.m_vertexArray;
    m_vertexBuffer = other.m_vertexBuffer;
    m_indexBuffer = other.m_indexBuffer;
    m_indexCount = other.m_indexCount;
    m_drawMode = other.m_drawMode;

    other.m_vertexArray = 0;
    other.m_vertexBuffer = 0;
    other.m_indexBuffer = 0;
    other.m_indexCount = 0;
    return *this;
}

void Mesh::Draw() const
{
    if (m_vertexArray == 0)
    {
        return;
    }

    glBindVertexArray(m_vertexArray);
    glDrawElements(m_drawMode, m_indexCount, GL_UNSIGNED_INT, nullptr);
    glBindVertexArray(0);
}

void Mesh::Release()
{
    if (m_indexBuffer != 0)
    {
        glDeleteBuffers(1, &m_indexBuffer);
        m_indexBuffer = 0;
    }
    if (m_vertexBuffer != 0)
    {
        glDeleteBuffers(1, &m_vertexBuffer);
        m_vertexBuffer = 0;
    }
    if (m_vertexArray != 0)
    {
        glDeleteVertexArrays(1, &m_vertexArray);
        m_vertexArray = 0;
    }
    m_indexCount = 0;
}

Mesh Mesh::CreateCube(float size)
{
    const float half = size * 0.5f;

    struct Face
    {
        glm::vec3 normal;
        glm::vec3 u;
        glm::vec3 v;
        glm::vec3 center;
    };

    // u x v == normal, which keeps every face counter-clockwise when seen from outside.
    const Face faces[] = {
        {{ 1.0f,  0.0f,  0.0f}, {0.0f, 1.0f, 0.0f}, {0.0f, 0.0f, 1.0f}, { half, 0.0f, 0.0f}},
        {{-1.0f,  0.0f,  0.0f}, {0.0f, 0.0f, 1.0f}, {0.0f, 1.0f, 0.0f}, {-half, 0.0f, 0.0f}},
        {{ 0.0f,  1.0f,  0.0f}, {0.0f, 0.0f, 1.0f}, {1.0f, 0.0f, 0.0f}, {0.0f,  half, 0.0f}},
        {{ 0.0f, -1.0f,  0.0f}, {1.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 1.0f}, {0.0f, -half, 0.0f}},
        {{ 0.0f,  0.0f,  1.0f}, {1.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, {0.0f, 0.0f,  half}},
        {{ 0.0f,  0.0f, -1.0f}, {0.0f, 1.0f, 0.0f}, {1.0f, 0.0f, 0.0f}, {0.0f, 0.0f, -half}},
    };

    std::vector<Vertex> vertices;
    std::vector<std::uint32_t> indices;
    vertices.reserve(24);
    indices.reserve(36);

    for (const Face& face : faces)
    {
        const std::uint32_t base = static_cast<std::uint32_t>(vertices.size());
        const glm::vec3 corners[] = {
            face.center + (-face.u - face.v) * half,
            face.center + ( face.u - face.v) * half,
            face.center + ( face.u + face.v) * half,
            face.center + (-face.u + face.v) * half,
        };

        for (const glm::vec3& corner : corners)
        {
            vertices.push_back({corner, face.normal});
        }

        indices.push_back(base + 0);
        indices.push_back(base + 1);
        indices.push_back(base + 2);
        indices.push_back(base + 0);
        indices.push_back(base + 2);
        indices.push_back(base + 3);
    }

    return Mesh(std::move(vertices), std::move(indices), GL_TRIANGLES);
}

Mesh Mesh::CreateGrid(float halfExtent, float spacing)
{
    std::vector<Vertex> vertices;
    std::vector<std::uint32_t> indices;

    const glm::vec3 up(0.0f, 1.0f, 0.0f);
    const float safeSpacing = spacing > 0.001f ? spacing : 1.0f;

    for (float offset = -halfExtent; offset <= halfExtent + 0.001f; offset += safeSpacing)
    {
        const std::uint32_t base = static_cast<std::uint32_t>(vertices.size());

        vertices.push_back({glm::vec3(offset, 0.0f, -halfExtent), up});
        vertices.push_back({glm::vec3(offset, 0.0f,  halfExtent), up});
        vertices.push_back({glm::vec3(-halfExtent, 0.0f, offset), up});
        vertices.push_back({glm::vec3( halfExtent, 0.0f, offset), up});

        indices.push_back(base + 0);
        indices.push_back(base + 1);
        indices.push_back(base + 2);
        indices.push_back(base + 3);
    }

    return Mesh(std::move(vertices), std::move(indices), GL_LINES);
}
