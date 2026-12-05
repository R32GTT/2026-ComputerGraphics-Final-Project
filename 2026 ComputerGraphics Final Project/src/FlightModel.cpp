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
    constexpr float kMaxThrust = 18.0f * kMass;
    constexpr float kZeroLiftDrag = 0.038f;
    constexpr float kInducedDrag = 0.045f;
    constexpr float kStallSpeed = 45.0f;
    constexpr float kStallAngle = 0.62f;
    constexpr float kStallExitAngle = 0.46f;
    constexpr float kMaxSpeed = 430.0f;
    constexpr float kThrottleRate = 0.90f;

    float DampControl(float current, float target, float deltaTime)
    {
        return Math::Damp(current, target, 10.0f, deltaTime);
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

    const float speedRatio = std::clamp(speed / 150.0f, 0.55f, 1.0f);

    // Stick force gets heavier near the stall angle, so a full pull builds into
    // the buffet instead of snapping straight into a stall.
    const glm::vec3 forwardBefore = Forward(state);
    const glm::vec3 upBefore = Up(state);
    const float aoaBefore = std::atan2(
        -glm::dot(state.velocity, upBefore),
        std::max(glm::dot(state.velocity, forwardBefore), 1.0f));

    float pitchAuthority = 1.0f;
    if (state.pitchControl != 0.0f)
    {
        const float signedAoA = state.pitchControl > 0.0f ? aoaBefore : -aoaBefore;
        const float limitStart = kStallAngle * 0.55f;
        const float nearLimit = std::clamp(
            (signedAoA - limitStart) / (kStallAngle - limitStart),
            0.0f,
            1.0f);
        pitchAuthority = 1.0f - 0.85f * nearLimit * nearLimit * (3.0f - 2.0f * nearLimit);
    }

    // Angular motion is rate-based; the force model below turns the velocity vector.
    const float pitchAngle = state.pitchControl * 1.5f * speedRatio * pitchAuthority * dt;
    const float rollAngle = state.rollControl * 3.2f * speedRatio * dt;
    const float yawAngle = state.yawControl * 0.65f * speedRatio * dt;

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
    const float verticalSupport = std::max(liftDirection.y, 0.35f);
    const float requiredLift = kMass * kGravity / verticalSupport;
    const float trimCoefficient =
        requiredLift / std::max(liftAreaPressure, 0.001f);

    const bool lowSpeedStall =
        speed < kStallSpeed && state.angleOfAttack > 0.15f;
    const bool highAoAStall = state.angleOfAttack > kStallAngle;
    if (state.stalled)
    {
        state.stalled =
            state.angleOfAttack > kStallExitAngle || speed < kStallSpeed;
    }
    else
    {
        state.stalled = lowSpeedStall || highAoAStall;
    }

    float liftCoefficient = trimCoefficient + 2.0f * state.angleOfAttack;
    liftCoefficient = glm::clamp(liftCoefficient, -1.5f, 3.0f);
    if (state.stalled)
    {
        const float severity = std::clamp(
            (state.angleOfAttack - kStallExitAngle) / (kStallAngle - kStallExitAngle),
            0.0f,
            1.0f);
        liftCoefficient *= 0.75f - 0.30f * severity;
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

    // Weathervane the fuselage: damp sideways flow without cancelling the
    // vertical flow that produces angle of attack and lift.
    const glm::vec3 right = Right(state);
    const float sideSlipSpeed = glm::dot(state.velocity, right);
    acceleration += right * std::clamp(-sideSlipSpeed * 3.0f, -90.0f, 90.0f);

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
    state.gForce = std::min(liftAcceleration, 120.0f) / kGravity;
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
