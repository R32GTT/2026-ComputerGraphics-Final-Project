#pragma once

#include "Camera.h"

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

struct AircraftState;
class Enemy;
class Terrain;

class CameraRig
{
public:
    void Reset();
    void ToggleCockpit();
    bool IsCockpit() const { return m_cockpit; }

    void Update(
        const AircraftState& player,
        bool playerAlive,
        const glm::vec3& crashPosition,
        const Enemy* target,
        bool lockHeld,
        float deltaTime,
        int width,
        int height,
        const Terrain& terrain,
        Camera& camera);

private:
    bool m_cockpit = false;
    float m_lockWeight = 0.0f;
    glm::vec3 m_lockOffset{0.0f};
    bool m_hasLockOffset = false;
    glm::quat m_chaseOrientation{1.0f, 0.0f, 0.0f, 0.0f};
    bool m_hasChaseOrientation = false;
};
