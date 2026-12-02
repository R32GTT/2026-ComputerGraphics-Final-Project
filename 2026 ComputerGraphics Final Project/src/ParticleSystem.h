#pragma once

#include "Shader.h"

#include <glm/glm.hpp>

#include <random>
#include <vector>

class ParticleSystem
{
public:
    ParticleSystem() = default;

    void Initialize();
    void Update(float deltaTime);
    void Render(const glm::mat4& viewProjection, int viewportHeight);

    void Spawn(
        const glm::vec3& position,
        const glm::vec3& velocity,
        const glm::vec3& colorStart,
        const glm::vec3& colorEnd,
        float sizeStart,
        float sizeEnd,
        float lifetime,
        float drag = 0.0f,
        float gravity = 0.0f);

    void SpawnExplosion(const glm::vec3& position, float scale);

    int ParticleCount() const { return static_cast<int>(m_particles.size()); }

private:
    struct Particle
    {
        glm::vec3 position{0.0f};
        glm::vec3 velocity{0.0f};
        glm::vec3 colorStart{1.0f};
        glm::vec3 colorEnd{0.0f};
        float sizeStart = 1.0f;
        float sizeEnd = 0.0f;
        float life = 1.0f;
        float maxLife = 1.0f;
        float drag = 0.0f;
        float gravity = 0.0f;
    };

    struct GpuParticle
    {
        glm::vec3 position{0.0f};
        float size = 1.0f;
        glm::vec4 color{1.0f};
    };

    static constexpr int MaxParticles = 12000;

    Shader m_shader;
    GLuint m_vertexArray = 0;
    GLuint m_vertexBuffer = 0;
    std::vector<Particle> m_particles;
    std::vector<GpuParticle> m_gpuParticles;
    std::mt19937 m_random{1337};
};
