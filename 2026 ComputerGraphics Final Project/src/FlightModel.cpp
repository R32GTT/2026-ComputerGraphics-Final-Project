#include "FlightModel.h"

#include "MathUtils.h"

#include <algorithm>
#include <cmath>

namespace
{
    constexpr float kGravity = 9.81f;
    constexpr float kMass = 8000.0f;
    constexpr float kAirDensity = 1.225f;
    constexpr float kWingArea = 38.0f;
    constexpr float kMaxThrust = 12.0f * kMass;
    constexpr float kZeroLiftDrag = 0.045f;
    constexpr float kInducedDrag = 0.060f;
    constexpr float kStallSpeed = 55.0f;
    constexpr float kMaxSpeed = 460.0f;
    constexpr float kThrottleRate = 0.55f;

    float DampControl(float current, float target, float deltaTime)
    {
        return Math::Damp(current, target, 9.0f, deltaTime);
    }
}

void FlightModel::Reset(
    AircraftState& state,
    const glm::vec3& position,
    float headingRadians,
    float speed)
{
    state.position = position;
    state.orientation = glm::angleAxis(headingRadians, glm::vec3(0.0f, 1.0f, 0.0f));
    state.velocity = Forward(state) * speed;
    state.speed = speed;
    state.throttle = 0.65f;
    state.pitchControl = 0.0f;
    state.rollControl = 0.0f;
    state.yawControl = 0.0f;
    state.angleOfAttack = 0.0f;
    state.gForce = 1.0f;
    state.stalled = false;
}

void FlightModel::Update(
    AircraftState& state,
    float pitchCommand,
    float rollCommand,
    float yawCommand,
    float throttleDelta,
    float deltaTime)
{
    if (deltaTime <= 0.0f)
    {
        return;
    }

    const float dt = std::min(deltaTime, 0.05f);

    state.throttle = std::clamp(
        state.throttle + throttleDelta * kThrottleRate * dt,
        0.0f,
        1.0f);

    state.pitchControl = DampControl(
        state.pitchControl,
        std::clamp(pitchCommand, -1.0f, 1.0f),
        dt);
    state.rollControl = DampControl(
        state.rollControl,
        std::clamp(rollCommand, -1.0f, 1.0f),
        dt);
    state.yawControl = DampControl(
        state.yawControl,
        std::clamp(yawCommand, -1.0f, 1.0f),
        dt);

    float speed = glm::length(state.velocity);
    if (speed < 1.0f)
    {
        speed = 1.0f;
    }

    const float speedRatio = std::clamp(speed / 150.0f, 0.30f, 1.15f);

    // Angular motion is rate-based; the force model below turns the velocity vector.
    const float pitchAngle = state.pitchControl * 1.05f * speedRatio * dt;
    const float rollAngle = state.rollControl * 2.25f * speedRatio * dt;
    const float yawAngle = state.yawControl * 0.50f * speedRatio * dt;

    state.orientation = glm::normalize(
        state.orientation * glm::angleAxis(pitchAngle, glm::vec3(1.0f, 0.0f, 0.0f)));
    state.orientation = glm::normalize(
        state.orientation * glm::angleAxis(rollAngle, glm::vec3(0.0f, 0.0f, -1.0f)));
    state.orientation = glm::normalize(
        state.orientation * glm::angleAxis(yawAngle, glm::vec3(0.0f, 1.0f, 0.0f)));

    const glm::vec3 forward = Forward(state);
    const glm::vec3 up = Up(state);

    speed = glm::length(state.velocity);
    const glm::vec3 velocityDirection =
        speed > 0.001f ? state.velocity / speed : forward;

    // Angle of attack: positive when the nose is above the velocity vector.
    state.angleOfAttack = std::atan2(
        -glm::dot(state.velocity, up),
        std::max(glm::dot(state.velocity, forward), 1.0f));

    glm::vec3 liftDirection = up - velocityDirection * glm::dot(up, velocityDirection);
    if (glm::dot(liftDirection, liftDirection) < 0.000001f)
    {
        liftDirection = up;
    }
    else
    {
        liftDirection = glm::normalize(liftDirection);
    }

    const float dynamicPressure = 0.5f * kAirDensity * speed * speed;
    const float liftAreaPressure = dynamicPressure * kWingArea;

    // Trim lift for 1g. Bank increases the required coefficient, which also
    // increases induced drag and produces a natural energy loss in turns.
    const float verticalSupport = std::max(liftDirection.y, 0.22f);
    const float requiredLift = kMass * kGravity / verticalSupport;
    const float trimCoefficient =
        requiredLift / std::max(liftAreaPressure, 0.001f);

    state.stalled =
        speed < kStallSpeed ||
        std::abs(state.angleOfAttack) > 0.42f;

    float liftCoefficient = trimCoefficient + 2.0f * state.angleOfAttack;
    liftCoefficient = std::clamp(liftCoefficient, -1.5f, 2.4f);
    if (state.stalled)
    {
        liftCoefficient *= 0.35f;
    }

    const float liftAcceleration =
        (liftAreaPressure * liftCoefficient) / kMass;
    const float dragCoefficient =
        kZeroLiftDrag + kInducedDrag * liftCoefficient * liftCoefficient;
    const float dragAcceleration =
        (liftAreaPressure * dragCoefficient) / kMass;

    const float thrustAcceleration = (state.throttle * kMaxThrust) / kMass;

    glm::vec3 acceleration(0.0f, -kGravity, 0.0f);
    acceleration += forward * thrustAcceleration;
    acceleration += -velocityDirection * dragAcceleration;
    acceleration += liftDirection * liftAcceleration;

    // Keep side-slip small without removing forward momentum.
    const glm::vec3 lateralVelocity =
        state.velocity - forward * glm::dot(state.velocity, forward);
    acceleration -= lateralVelocity * 0.30f;

    const float accelerationLength = glm::length(acceleration);
    if (accelerationLength > 120.0f)
    {
        acceleration *= 120.0f / accelerationLength;
    }

    state.velocity += acceleration * dt;

    const float newSpeed = glm::length(state.velocity);
    if (newSpeed > kMaxSpeed)
    {
        state.velocity *= kMaxSpeed / newSpeed;
    }

    state.position += state.velocity * dt;
    state.speed = glm::length(state.velocity);
    state.gForce = 1.0f + liftAcceleration / kGravity;
}

glm::vec3 FlightModel::Forward(const AircraftState& state)
{
    return glm::normalize(state.orientation * glm::vec3(0.0f, 0.0f, -1.0f));
}

glm::vec3 FlightModel::Up(const AircraftState& state)
{
    return glm::normalize(state.orientation * glm::vec3(0.0f, 1.0f, 0.0f));
}

glm::vec3 FlightModel::Right(const AircraftState& state)
{
    return glm::normalize(state.orientation * glm::vec3(1.0f, 0.0f, 0.0f));
}
