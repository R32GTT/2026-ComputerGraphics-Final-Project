#include "Camera.h"

#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cmath>

namespace
{
    constexpr float kPi = 3.14159265358979323846f;
    constexpr float kDegreesToRadians = kPi / 180.0f;
    constexpr float kPitchLimit = 89.0f * kDegreesToRadians;
}

Camera::Camera()
{
    SetLookAt(glm::vec3(0.0f, 1.0f, 0.0f));
}

void Camera::SetLookAt(const glm::vec3& target)
{
    const glm::vec3 direction = glm::normalize(target - m_position);
    m_yawRadians = std::atan2(direction.z, direction.x);
    m_pitchRadians = std::asin(std::clamp(direction.y, -1.0f, 1.0f));
    ClampPitch();
}

void Camera::SetAspectRatio(float aspectRatio)
{
    if (aspectRatio > 0.0f)
    {
        m_aspectRatio = aspectRatio;
    }
}

void Camera::Rotate(float mouseDeltaX, float mouseDeltaY)
{
    m_yawRadians += mouseDeltaX * m_mouseSensitivity * kDegreesToRadians;
    m_pitchRadians -= mouseDeltaY * m_mouseSensitivity * kDegreesToRadians;
    ClampPitch();

    if (m_yawRadians > kPi)
    {
        m_yawRadians -= 2.0f * kPi;
    }
    else if (m_yawRadians < -kPi)
    {
        m_yawRadians += 2.0f * kPi;
    }
}

glm::vec3 Camera::Forward() const
{
    const float cosPitch = std::cos(m_pitchRadians);
    return glm::normalize(glm::vec3(
        cosPitch * std::cos(m_yawRadians),
        std::sin(m_pitchRadians),
        cosPitch * std::sin(m_yawRadians)));
}

glm::vec3 Camera::Right() const
{
    return glm::normalize(glm::cross(Forward(), glm::vec3(0.0f, 1.0f, 0.0f)));
}

glm::vec3 Camera::Up() const
{
    return glm::normalize(glm::cross(Right(), Forward()));
}

glm::mat4 Camera::View() const
{
    return glm::lookAt(m_position, m_position + Forward(), glm::vec3(0.0f, 1.0f, 0.0f));
}

glm::mat4 Camera::Projection() const
{
    return glm::perspective(
        m_fieldOfViewDegrees * kDegreesToRadians,
        m_aspectRatio,
        m_nearPlane,
        m_farPlane);
}

glm::mat4 Camera::ViewProjection() const
{
    return Projection() * View();
}

void Camera::ClampPitch()
{
    m_pitchRadians = std::clamp(m_pitchRadians, -kPitchLimit, kPitchLimit);
}
