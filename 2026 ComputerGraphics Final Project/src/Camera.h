#pragma once

#include <glm/glm.hpp>

class Camera
{
public:
    Camera();

    void SetPose(const glm::vec3& position, const glm::vec3& target, const glm::vec3& up);
    void SetPerspective(float fieldOfViewDegrees, float aspectRatio, float nearPlane, float farPlane);

    const glm::vec3& Position() const { return m_position; }
    const glm::mat4& View() const { return m_view; }
    const glm::mat4& Projection() const { return m_projection; }
    glm::mat4 ViewProjection() const { return m_projection * m_view; }

private:
    glm::vec3 m_position{0.0f};
    glm::mat4 m_view{1.0f};
    glm::mat4 m_projection{1.0f};
};
