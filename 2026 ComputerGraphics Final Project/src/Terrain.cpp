#include "Terrain.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace
{
    float Island(
        float x,
        float z,
        float centerX,
        float centerZ,
        float radiusX,
        float radiusZ,
        float amplitude)
    {
        const float dx = (x - centerX) / radiusX;
        const float dz = (z - centerZ) / radiusZ;
        return amplitude * std::exp(-(dx * dx + dz * dz) * 1.8f);
    }

    glm::vec3 TerrainColor(float height, float slope, float x, float z)
    {
        const float variation = 0.85f + 0.15f * std::sin(x * 0.09f) * std::cos(z * 0.07f);

        if (height < 1.0f)
        {
            return glm::vec3(0.045f, 0.075f, 0.080f);
        }
        if (height < 14.0f)
        {
            return glm::vec3(0.52f, 0.47f, 0.30f) * variation;
        }
        if (slope > 0.48f || height > 320.0f)
        {
            return glm::vec3(0.18f, 0.17f, 0.16f) * variation;
        }

        const float altitudeBlend = std::clamp((height - 100.0f) / 260.0f, 0.0f, 1.0f);
        const glm::vec3 grass(0.075f, 0.19f, 0.065f);
        const glm::vec3 highland(0.15f, 0.17f, 0.10f);
        return glm::mix(grass, highland, altitudeBlend) * variation;
    }
}

void Terrain::Initialize()
{
    constexpr int segments = 180;
    const float step = (m_halfExtent * 2.0f) / static_cast<float>(segments);
    const int verticesPerSide = segments + 1;

    std::vector<Vertex> vertices;
    std::vector<std::uint32_t> indices;
    vertices.reserve(static_cast<std::size_t>(verticesPerSide * verticesPerSide));
    indices.reserve(static_cast<std::size_t>(segments * segments * 6));

    for (int z = 0; z <= segments; ++z)
    {
        const float worldZ = -m_halfExtent + step * static_cast<float>(z);
        for (int x = 0; x <= segments; ++x)
        {
            const float worldX = -m_halfExtent + step * static_cast<float>(x);
            const float height = HeightFunction(worldX, worldZ);

            const float sample = step * 0.5f;
            const float heightLeft = HeightFunction(worldX - sample, worldZ);
            const float heightRight = HeightFunction(worldX + sample, worldZ);
            const float heightDown = HeightFunction(worldX, worldZ - sample);
            const float heightUp = HeightFunction(worldX, worldZ + sample);

            const glm::vec3 normal = glm::normalize(glm::vec3(
                heightLeft - heightRight,
                2.0f * sample,
                heightDown - heightUp));

            const float slope = 1.0f - normal.y;
            vertices.push_back({
                glm::vec3(worldX, height, worldZ),
                normal,
                TerrainColor(height, slope, worldX, worldZ)});
        }
    }

    for (int z = 0; z < segments; ++z)
    {
        for (int x = 0; x < segments; ++x)
        {
            const std::uint32_t topLeft =
                static_cast<std::uint32_t>(z * verticesPerSide + x);
            const std::uint32_t topRight = topLeft + 1;
            const std::uint32_t bottomLeft =
                static_cast<std::uint32_t>((z + 1) * verticesPerSide + x);
            const std::uint32_t bottomRight = bottomLeft + 1;

            indices.push_back(topLeft);
            indices.push_back(bottomLeft);
            indices.push_back(topRight);
            indices.push_back(topRight);
            indices.push_back(bottomLeft);
            indices.push_back(bottomRight);
        }
    }

    m_terrain = Mesh(std::move(vertices), std::move(indices));

    const float waterExtent = 30000.0f;
    const glm::vec3 waterColor(0.045f, 0.12f, 0.18f);
    std::vector<Vertex> waterVertices = {
        {glm::vec3(-waterExtent, 0.0f, -waterExtent), glm::vec3(0.0f, 1.0f, 0.0f), waterColor},
        {glm::vec3( waterExtent, 0.0f, -waterExtent), glm::vec3(0.0f, 1.0f, 0.0f), waterColor},
        {glm::vec3( waterExtent, 0.0f,  waterExtent), glm::vec3(0.0f, 1.0f, 0.0f), waterColor},
        {glm::vec3(-waterExtent, 0.0f,  waterExtent), glm::vec3(0.0f, 1.0f, 0.0f), waterColor},
    };
    std::vector<std::uint32_t> waterIndices = {0, 2, 1, 0, 3, 2};
    m_water = Mesh(std::move(waterVertices), std::move(waterIndices));
}

void Terrain::Draw(Shader& shader) const
{
    const glm::mat4 identity(1.0f);
    shader.SetMat4("uModel", identity);
    shader.SetMat3("uNormalMatrix", glm::mat3(1.0f));
    shader.SetVec3("uEmissive", glm::vec3(0.0f));
    shader.SetFloat("uAlpha", 1.0f);
    shader.SetBool("uUseLighting", true);
    shader.SetFloat("uSpecularStrength", 0.06f);
    shader.SetVec3("uBaseColor", glm::vec3(1.0f));
    shader.SetFloat("uMetallic", 0.0f);
    shader.SetFloat("uRoughness", 0.9f);
    m_terrain.Draw();

    shader.SetFloat("uSpecularStrength", 0.65f);
    shader.SetVec3("uBaseColor", glm::vec3(1.0f));
    shader.SetFloat("uMetallic", 0.0f);
    shader.SetFloat("uRoughness", 0.08f);
    m_water.Draw();
}

float Terrain::HeightAt(float x, float z) const
{
    return HeightFunction(x, z);
}

float Terrain::SurfaceHeightAt(float x, float z) const
{
    return std::max(0.0f, HeightFunction(x, z));
}

float Terrain::HeightFunction(float x, float z)
{
    float height = -18.0f;
    height += Island(x, z, 0.0f, -500.0f, 3300.0f, 3000.0f, 420.0f);
    height += Island(x, z, -2800.0f, 2600.0f, 1900.0f, 1700.0f, 260.0f);
    height += Island(x, z, 3000.0f, 3000.0f, 2200.0f, 2000.0f, 300.0f);
    height += Island(x, z, 2300.0f, -2800.0f, 1600.0f, 1400.0f, 220.0f);
    height += 18.0f * std::sin(x * 0.0017f + 0.8f) * std::cos(z * 0.0013f - 0.4f);
    height += 8.0f * std::sin(x * 0.005f + z * 0.003f);
    return height;
}
