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
    //잘못된 입력이 들어 왔을 때 기존 카메라 상태 유지하기
    glm::vec3 direction = target - position;

    if (glm::length(direction) < 0.0001f) return;

    glm::vec3 right = glm::cross(glm::normalize(direction), up);

    if (glm::length(right) < 0.0001f) return;

    m_position = position;
    m_view = glm::lookAt(position, target, up);
}

void Camera::SetPerspective(
    float fieldOfViewDegrees,
    float aspectRatio,
    float nearPlane,
    float farPlane)
{
    //다른 매개변수들 예외 처리 추가
    if (fieldOfViewDegrees <= 0.0f || fieldOfViewDegrees >= 180.0f) return;

    if (nearPlane <= 0.0f || farPlane <= nearPlane) return;

    const float safeAspect = aspectRatio > 0.0f ? aspectRatio : (16.0f / 9.0f);
    m_projection = glm::perspective(
        fieldOfViewDegrees * Math::DegreesToRadians,
        safeAspect,
        nearPlane,
        farPlane);
}
