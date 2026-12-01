#pragma once

#include <glm/glm.hpp>

class Camera
{
public:
    Camera();

    void SetPosition(const glm::vec3& position) { m_position = position; }
    void SetLookAt(const glm::vec3& target);
    void SetAspectRatio(float aspectRatio);
    void Rotate(float mouseDeltaX, float mouseDeltaY);

    const glm::vec3& Position() const { return m_position; }
    glm::vec3 Forward() const;
    glm::vec3 Right() const;
    glm::vec3 Up() const;

    glm::mat4 View() const;
    glm::mat4 Projection() const;
    glm::mat4 ViewProjection() const;

    float FieldOfViewDegrees() const { return m_fieldOfViewDegrees; }

private:
    void ClampPitch();

    glm::vec3 m_position{9.0f, 6.0f, 15.0f};
    float m_yawRadians = 0.0f;
    float m_pitchRadians = 0.0f;
    float m_fieldOfViewDegrees = 60.0f;
    float m_aspectRatio = 16.0f / 9.0f;
    float m_nearPlane = 0.1f;
    float m_farPlane = 2000.0f;
    float m_mouseSensitivity = 0.12f; // Degrees per pixel.
};
