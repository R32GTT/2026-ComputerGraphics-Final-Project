#include "Camera.h"

#include <glm/gtc/matrix_transform.hpp>

#include "MathUtils.h"

Camera::Camera()
{
    SetPose(
        glm::vec3(0.0f, 500.0f, 1500.0f),
        glm::vec3(0.0f, 500.0f, 0.0f),
        glm::vec3(0.0f, 1.0f, 0.0f));
    SetPerspective(70.0f, 16.0f / 9.0f, 0.5f, 30000.0f);
}

void Camera::SetPose(const glm::vec3& position, const glm::vec3& target, const glm::vec3& up)
{
    m_position = position;
    m_view = glm::lookAt(position, target, up);
}

void Camera::SetPerspective(
    float fieldOfViewDegrees,
    float aspectRatio,
    float nearPlane,
    float farPlane)
{
    const float safeAspect = aspectRatio > 0.0f ? aspectRatio : (16.0f / 9.0f);
    m_projection = glm::perspective(
        fieldOfViewDegrees * Math::DegreesToRadians,
        safeAspect,
        nearPlane,
        farPlane);
}
