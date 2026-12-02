#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

struct AircraftState
{
    glm::vec3 position{0.0f, 600.0f, 1200.0f};
    glm::quat orientation{1.0f, 0.0f, 0.0f, 0.0f};
    glm::vec3 velocity{0.0f, 0.0f, -180.0f};
    float speed = 180.0f;
    float throttle = 0.65f;
    float pitchControl = 0.0f;
    float rollControl = 0.0f;
    float yawControl = 0.0f;
    float angleOfAttack = 0.0f;
    float gForce = 1.0f;
    bool stalled = false;
};

class FlightModel
{
public:
    static void Reset(AircraftState& state, const glm::vec3& position, float headingRadians, float speed);
    static void Update(
        AircraftState& state,
        float pitchCommand,
        float rollCommand,
        float yawCommand,
        float throttleDelta,
        float deltaTime);

    static glm::vec3 Forward(const AircraftState& state);
    static glm::vec3 Up(const AircraftState& state);
    static glm::vec3 Right(const AircraftState& state);
};
