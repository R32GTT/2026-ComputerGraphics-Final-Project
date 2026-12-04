#include "CameraRig.h"

#include "Enemy.h"
#include "FlightModel.h"
#include "MathUtils.h"
#include "Terrain.h"

#include <algorithm>
#include <cmath>

namespace
{
    const glm::vec3 kChaseEyeLocal(0.0f, 5.2f, 19.0f);
    const glm::vec3 kChaseLookLocal(0.0f, 2.4f, -32.0f);
    const glm::vec3 kCockpitEyeLocal(0.0f, 1.10f, -1.55f);
    const glm::vec3 kCrashEyeOffset(35.0f, 25.0f, 35.0f);
    const glm::vec3 kWorldUp(0.0f, 1.0f, 0.0f);

    constexpr float kLockDistance = 19.0f;
    constexpr float kLockHeight = 5.2f;
    constexpr float kLockWeightRate = 18.0f;
    constexpr float kChaseOrientationRate = 7.5f;
    constexpr float kGroundClearance = 3.0f;

    glm::vec3 SafeDirection(const glm::vec3& direction, const glm::vec3& fallback)
    {
        const float lengthSquared = glm::dot(direction, direction);
        if (lengthSquared > 0.000001f)
        {
            return direction / std::sqrt(lengthSquared);
        }

        const float fallbackLengthSquared = glm::dot(fallback, fallback);
        if (fallbackLengthSquared > 0.000001f)
        {
            return fallback / std::sqrt(fallbackLengthSquared);
        }

        return glm::vec3(0.0f, 0.0f, -1.0f);
    }

    glm::vec3 RotateDirection(const glm::vec3& from, const glm::vec3& to, float weight)
    {
        const glm::vec3 a = glm::normalize(from);
        const glm::vec3 b = glm::normalize(to);
        const float cosine = std::clamp(glm::dot(a, b), -1.0f, 1.0f);

        if (cosine > 0.9999f)
        {
            return glm::normalize(glm::mix(a, b, weight));
        }

        if (cosine < -0.9999f)
        {
            glm::vec3 axis = glm::cross(a, kWorldUp);
            if (glm::dot(axis, axis) < 0.000001f)
            {
                axis = glm::cross(a, glm::vec3(1.0f, 0.0f, 0.0f));
            }
            axis = glm::normalize(axis);
            return glm::normalize(glm::angleAxis(Math::Pi * weight, axis) * a);
        }

        const float angle = std::acos(cosine);
        const glm::vec3 axis = glm::normalize(glm::cross(a, b));
        return glm::normalize(glm::angleAxis(angle * weight, axis) * a);
    }

    void ClampCameraHeight(const Terrain& terrain, glm::vec3& eye)
    {
        eye.y = std::max(
            eye.y,
            terrain.SurfaceHeightAt(eye.x, eye.z) + kGroundClearance);
    }
}

void CameraRig::Reset()
{
    m_cockpit = false;
    m_lockWeight = 0.0f;
    m_lockOffset = glm::vec3(0.0f);
    m_hasLockOffset = false;
    m_chaseOrientation = glm::quat(1.0f, 0.0f, 0.0f, 0.0f);
    m_hasChaseOrientation = false;
}

void CameraRig::ToggleCockpit()
{
    m_cockpit = !m_cockpit;
    m_lockWeight = 0.0f;
    m_hasLockOffset = false;
    m_hasChaseOrientation = false;
}

void CameraRig::Update(
    const AircraftState& player,
    bool playerAlive,
    const glm::vec3& crashPosition,
    const Enemy* target,
    bool lockHeld,
    float deltaTime,
    int width,
    int height,
    const Terrain& terrain,
    Camera& camera)
{
    const float aspect = height > 0
        ? static_cast<float>(width) / static_cast<float>(height)
        : (16.0f / 9.0f);

    if (!playerAlive)
    {
        m_lockWeight = 0.0f;
        m_hasLockOffset = false;
        m_hasChaseOrientation = false;

        const glm::vec3 eye = crashPosition + kCrashEyeOffset;
        camera.SetPose(eye, crashPosition, kWorldUp);
        camera.SetPerspective(65.0f, aspect, 0.4f, 30000.0f);
        return;
    }

    const glm::vec3 playerForward = FlightModel::Forward(player);
    const glm::vec3 playerUp = FlightModel::Up(player);

    if (m_cockpit)
    {
        m_lockWeight = 0.0f;
        m_hasLockOffset = false;

        const glm::vec3 eye =
            player.position + player.orientation * kCockpitEyeLocal;
        camera.SetPose(eye, eye + playerForward * 200.0f, playerUp);
        camera.SetPerspective(78.0f, aspect, 0.35f, 30000.0f);
        return;
    }

    const glm::vec3 baseEye =
        player.position + player.orientation * kChaseEyeLocal;
    const glm::vec3 baseLook =
        player.position + player.orientation * kChaseLookLocal;
    const glm::quat baseOrientation =
        Math::LookRotation(baseLook - baseEye, playerUp);

    if (!m_hasChaseOrientation)
    {
        m_chaseOrientation = baseOrientation;
        m_hasChaseOrientation = true;
    }
    else
    {
        glm::quat target = baseOrientation;
        if (glm::dot(m_chaseOrientation, target) < 0.0f)
        {
            target = -target;
        }

        const float blend = 1.0f - std::exp(-kChaseOrientationRate * deltaTime);
        m_chaseOrientation = glm::normalize(
            glm::slerp(m_chaseOrientation, target, blend));
    }

    const bool lockActive = lockHeld && target != nullptr;
    m_lockWeight = Math::Damp(
        m_lockWeight,
        lockActive ? 1.0f : 0.0f,
        kLockWeightRate,
        deltaTime);

    if (m_lockWeight < 0.0005f)
    {
        m_lockWeight = 0.0f;
    }
    else if (lockActive && m_lockWeight > 0.999f)
    {
        m_lockWeight = 1.0f;
    }

    if (lockActive)
    {
        const glm::vec3 targetDirection = SafeDirection(
            target->Position() - player.position,
            playerForward);
        m_lockOffset = -targetDirection * kLockDistance + kWorldUp * kLockHeight;
        m_hasLockOffset = true;
    }
    else if (m_lockWeight <= 0.0f)
    {
        m_hasLockOffset = false;
    }

    if (m_lockWeight > 0.0f && m_hasLockOffset)
    {
        const glm::vec3 baseOffset = baseEye - player.position;
        const glm::vec3 lockOffset = m_lockOffset;
        const glm::vec3 direction = RotateDirection(
            baseOffset,
            lockOffset,
            m_lockWeight);
        const float offsetLength = glm::mix(
            glm::length(baseOffset),
            glm::length(lockOffset),
            m_lockWeight);

        glm::vec3 eye = player.position + direction * offsetLength;
        ClampCameraHeight(terrain, eye);

        const glm::vec3 lockEye = player.position + lockOffset;
        glm::quat lockOrientation = Math::LookRotation(
            player.position - lockEye,
            kWorldUp);
        if (glm::dot(m_chaseOrientation, lockOrientation) < 0.0f)
        {
            lockOrientation = -lockOrientation;
        }

        const glm::quat orientation = glm::normalize(glm::slerp(
            m_chaseOrientation,
            lockOrientation,
            m_lockWeight));

        camera.SetPose(
            eye,
            eye + orientation * glm::vec3(0.0f, 0.0f, -1.0f),
            orientation * kWorldUp);
        camera.SetPerspective(68.0f, aspect, 0.5f, 30000.0f);
        return;
    }

    glm::vec3 eye = baseEye;
    ClampCameraHeight(terrain, eye);
    camera.SetPose(
        eye,
        eye + m_chaseOrientation * glm::vec3(0.0f, 0.0f, -1.0f),
        m_chaseOrientation * kWorldUp);
    camera.SetPerspective(68.0f, aspect, 0.5f, 30000.0f);
}
