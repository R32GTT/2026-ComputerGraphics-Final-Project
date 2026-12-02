#include "ParticleSystem.h"

#include "Assets.h"
#include "MathUtils.h"

#include <algorithm>
#include <cmath>
#include <cstddef>

void ParticleSystem::Initialize()
{
    m_shader.LoadFromFiles(
        Assets::Get("shaders/particle.vert").string(),
        Assets::Get("shaders/particle.frag").string());

    glGenVertexArrays(1, &m_vertexArray);
    glGenBuffers(1, &m_vertexBuffer);

    glBindVertexArray(m_vertexArray);
    glBindBuffer(GL_ARRAY_BUFFER, m_vertexBuffer);
    glBufferData(
        GL_ARRAY_BUFFER,
        static_cast<GLsizeiptr>(MaxParticles * sizeof(GpuParticle)),
        nullptr,
        GL_DYNAMIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(GpuParticle),
        reinterpret_cast<const void*>(offsetof(GpuParticle, position)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, sizeof(GpuParticle),
        reinterpret_cast<const void*>(offsetof(GpuParticle, color)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, sizeof(GpuParticle),
        reinterpret_cast<const void*>(offsetof(GpuParticle, size)));

    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    m_particles.reserve(MaxParticles);
    m_gpuParticles.reserve(MaxParticles);
}

void ParticleSystem::Update(float deltaTime)
{
    if (deltaTime <= 0.0f)
    {
        return;
    }

    for (Particle& particle : m_particles)
    {
        particle.life -= deltaTime;
        if (particle.life <= 0.0f)
        {
            continue;
        }

        particle.velocity += glm::vec3(0.0f, particle.gravity, 0.0f) * deltaTime;
        particle.velocity *= std::exp(-particle.drag * deltaTime);
        particle.position += particle.velocity * deltaTime;
    }

    m_particles.erase(
        std::remove_if(
            m_particles.begin(),
            m_particles.end(),
            [](const Particle& particle) { return particle.life <= 0.0f; }),
        m_particles.end());
}

void ParticleSystem::Render(const glm::mat4& viewProjection, int viewportHeight)
{
    if (m_particles.empty() || m_vertexArray == 0 || viewportHeight <= 0)
    {
        return;
    }

    m_gpuParticles.clear();
    m_gpuParticles.reserve(m_particles.size());

    for (const Particle& particle : m_particles)
    {
        const float lifeRatio = Math::Clamp01(particle.life / std::max(particle.maxLife, 0.001f));
        const float t = 1.0f - lifeRatio;
        const float alpha = std::clamp(lifeRatio * 2.2f, 0.0f, 1.0f);
        const glm::vec3 color = glm::mix(particle.colorStart, particle.colorEnd, t);
        const float size = particle.sizeStart + (particle.sizeEnd - particle.sizeStart) * t;

        m_gpuParticles.push_back({particle.position, size, glm::vec4(color, alpha)});
    }

    const GLboolean blendWasEnabled = glIsEnabled(GL_BLEND);
    GLboolean depthWriteWasEnabled = GL_TRUE;
    glGetBooleanv(GL_DEPTH_WRITEMASK, &depthWriteWasEnabled);

    glEnable(GL_PROGRAM_POINT_SIZE);
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);

    m_shader.Bind();
    m_shader.SetMat4("uViewProjection", viewProjection);
    m_shader.SetFloat("uViewportHeight", static_cast<float>(viewportHeight));

    glBindVertexArray(m_vertexArray);
    glBindBuffer(GL_ARRAY_BUFFER, m_vertexBuffer);
    glBufferSubData(
        GL_ARRAY_BUFFER,
        0,
        static_cast<GLsizeiptr>(m_gpuParticles.size() * sizeof(GpuParticle)),
        m_gpuParticles.data());
    glDrawArrays(GL_POINTS, 0, static_cast<GLsizei>(m_gpuParticles.size()));
    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    glDepthMask(depthWriteWasEnabled);
    if (blendWasEnabled)
    {
        glEnable(GL_BLEND);
    }
    else
    {
        glDisable(GL_BLEND);
    }
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

void ParticleSystem::Spawn(
    const glm::vec3& position,
    const glm::vec3& velocity,
    const glm::vec3& colorStart,
    const glm::vec3& colorEnd,
    float sizeStart,
    float sizeEnd,
    float lifetime,
    float drag,
    float gravity)
{
    if (static_cast<int>(m_particles.size()) >= MaxParticles || lifetime <= 0.0f)
    {
        return;
    }

    Particle particle;
    particle.position = position;
    particle.velocity = velocity;
    particle.colorStart = colorStart;
    particle.colorEnd = colorEnd;
    particle.sizeStart = sizeStart;
    particle.sizeEnd = sizeEnd;
    particle.life = lifetime;
    particle.maxLife = lifetime;
    particle.drag = drag;
    particle.gravity = gravity;
    m_particles.push_back(particle);
}

void ParticleSystem::SpawnExplosion(const glm::vec3& position, float scale)
{
    const int points = std::max(16, static_cast<int>(scale * 20.0f));
    std::uniform_real_distribution<float> direction(-1.0f, 1.0f);
    std::uniform_real_distribution<float> random01(0.0f, 1.0f);

    for (int i = 0; i < points; ++i)
    {
        glm::vec3 dir(direction(m_random), direction(m_random), direction(m_random));
        if (glm::dot(dir, dir) < 0.001f)
        {
            dir = glm::vec3(0.0f, 1.0f, 0.0f);
        }
        dir = glm::normalize(dir);

        const float speed = 25.0f + random01(m_random) * 130.0f * std::max(scale, 0.5f);
        const float life = 0.45f + random01(m_random) * 1.1f;
        const float size = (2.0f + random01(m_random) * 7.0f) * std::max(scale, 0.4f);

        Spawn(
            position + dir * random01(m_random) * scale * 2.0f,
            dir * speed,
            glm::vec3(8.0f, 2.6f, 0.7f),
            glm::vec3(0.35f, 0.02f, 0.0f),
            size,
            size * 0.35f,
            life,
            1.2f,
            -3.0f);
    }

    // White-hot center.
    for (int i = 0; i < std::max(4, points / 4); ++i)
    {
        glm::vec3 dir(direction(m_random), direction(m_random), direction(m_random));
        dir = glm::normalize(dir + glm::vec3(0.0f, 0.01f, 0.0f));
        Spawn(
            position,
            dir * (5.0f + random01(m_random) * 30.0f),
            glm::vec3(12.0f, 10.0f, 7.0f),
            glm::vec3(1.0f, 0.12f, 0.01f),
            2.0f * scale,
            0.5f,
            0.25f + random01(m_random) * 0.25f,
            2.0f,
            0.0f);
    }
}
