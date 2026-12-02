#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>

#include <algorithm>
#include <cmath>

namespace Math
{
    constexpr float Pi = 3.14159265358979323846f;
    constexpr float TwoPi = 6.28318530717958647692f;
    constexpr float DegreesToRadians = Pi / 180.0f;
    constexpr float RadiansToDegrees = 180.0f / Pi;

    inline float Clamp01(float value)
    {
        return std::clamp(value, 0.0f, 1.0f);
    }

    inline float Damp(float current, float target, float lambda, float deltaTime)
    {
        return target + (current - target) * std::exp(-lambda * deltaTime);
    }

    inline glm::vec3 Damp(
        const glm::vec3& current,
        const glm::vec3& target,
        float lambda,
        float deltaTime)
    {
        return target + (current - target) * std::exp(-lambda * deltaTime);
    }

    inline glm::vec3 MoveTowards(
        const glm::vec3& current,
        const glm::vec3& target,
        float maxAngleRadians)
    {
        const glm::vec3 from = glm::normalize(current);
        const glm::vec3 to = glm::normalize(target);
        const float dot = std::clamp(glm::dot(from, to), -1.0f, 1.0f);
        const float angle = std::acos(dot);
        if (angle <= maxAngleRadians || angle < 0.00001f)
        {
            return to;
        }

        glm::vec3 axis = glm::cross(from, to);
        if (glm::dot(axis, axis) < 0.000001f)
        {
            axis = glm::vec3(0.0f, 1.0f, 0.0f);
        }
        else
        {
            axis = glm::normalize(axis);
        }

        const glm::mat3 rotation = glm::mat3(glm::angleAxis(maxAngleRadians, axis));
        return glm::normalize(rotation * from);
    }

    inline glm::quat LookRotation(const glm::vec3& forward, const glm::vec3& upHint)
    {
        glm::vec3 f = glm::normalize(forward);
        glm::vec3 up = glm::normalize(upHint);
        if (std::abs(glm::dot(f, up)) > 0.98f)
        {
            up = std::abs(f.y) > 0.9f ? glm::vec3(0.0f, 0.0f, 1.0f) : glm::vec3(0.0f, 1.0f, 0.0f);
        }

        glm::vec3 right = glm::normalize(glm::cross(f, up));
        up = glm::normalize(glm::cross(right, f));

        glm::mat3 basis(1.0f);
        basis[0] = right;
        basis[1] = up;
        basis[2] = -f;
        return glm::normalize(glm::quat_cast(basis));
    }

    inline bool SegmentSphere(
        const glm::vec3& start,
        const glm::vec3& end,
        const glm::vec3& center,
        float radius,
        float& hitTime)
    {
        const glm::vec3 segment = end - start;
        const float segmentLengthSquared = glm::dot(segment, segment);
        if (segmentLengthSquared < 0.0000001f)
        {
            return glm::distance(start, center) <= radius;
        }

        const float t = std::clamp(
            glm::dot(center - start, segment) / segmentLengthSquared,
            0.0f,
            1.0f);
        const glm::vec3 closest = start + segment * t;
        if (glm::distance(closest, center) > radius)
        {
            return false;
        }

        hitTime = t;
        return true;
    }

    inline float AngleBetween(const glm::vec3& a, const glm::vec3& b)
    {
        const float dot = std::clamp(
            glm::dot(glm::normalize(a), glm::normalize(b)),
            -1.0f,
            1.0f);
        return std::acos(dot);
    }
}
