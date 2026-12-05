#include "Enemy.h"

#include "MathUtils.h"

#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cmath>
#include <random>
#include <utility>

namespace
{
    constexpr float kEnemyAcceleration = 8.0f;
    constexpr float kEnemyDeceleration = 14.0f;
    constexpr float kAdvancedLateralAccel = 80.0f;
    constexpr float kSimpleLateralAccel = 55.0f;
    constexpr float kAdvancedMaxTurnRate = 0.85f;
    constexpr float kSimpleMaxTurnRate = 0.60f;

    glm::vec3 FlatDirection(const glm::vec3& direction)
    {
        glm::vec3 flat(direction.x, 0.0f, direction.z);
        if (glm::dot(flat, flat) < 0.0001f)
        {
            return glm::vec3(0.0f, 0.0f, -1.0f);
        }
        return glm::normalize(flat);
    }
}

void Enemy::Spawn(
    int id,
    bool advanced,
    const glm::vec3& position,
    const glm::vec3& initialDirection)
{
    m_id = id;
    m_advanced = advanced;
    m_alive = true;
    m_position = position;
    m_forward = glm::normalize(initialDirection);
    m_speed = advanced ? 210.0f : 170.0f;
    m_throttle = 0.7f;
    m_bankAngle = 0.0f;
    m_time = 0.0f;
    m_stateLabel = advanced ? "ATTACK" : "PURSUIT";
    m_health = 100.0f;
    m_spawnFade = 0.0f;
    m_stealthAmount = 1.0f;

    //추가(적이 생성될 때 수동 알파값 초기화를 위해서)
    m_manualAlpha = 1.0f;

    m_stealth = false;
    m_stealthPhase = 0.0f;
    m_baseScale = 1.0f;
    m_scalePulse = 0.0f;
    m_scalePhase = 0.0f;
    m_currentScale = 1.0f;
    m_missileThreat = false;
    m_visualPitch = 0.0f;
    m_visualRoll = 0.0f;
    m_visualYaw = 0.0f;

    m_visual.ConfigureEnemy();

    static std::mt19937 random(9001);
    std::uniform_real_distribution<float> phase(0.0f, Math::TwoPi);
    m_stealthPhase = phase(random);
    m_scalePhase = phase(random);
}

void Enemy::SetModel(std::shared_ptr<const Model> model)
{
    m_visual.SetModel(std::move(model));
}

void Enemy::SetStealth(bool stealth, float phaseOffset)
{
    m_stealth = stealth;
    m_stealthPhase = phaseOffset;
}

//SetAlpha 함수 작성
void Enemy::SetAlpha(float alpha)
{
    //false 설정 이유는 기존 스텔스 효과와 
    //제가 직접 설정한 알파값이 충돌하지 않도록 하기 위해서
    m_stealth = false;

    m_manualAlpha = std::clamp(alpha, 0.0f, 1.0f);

    m_stealthAmount = m_manualAlpha;

}

void Enemy::SetScalePulse(float baseScale, bool pulse, float phaseOffset)
{
    m_baseScale = baseScale;
    m_scalePulse = pulse ? 1.0f : 0.0f;
    m_scalePhase = phaseOffset;
}

void Enemy::SetMissileThreat(bool threatened, const glm::vec3& missilePosition)
{
    m_missileThreat = threatened;
    m_missilePosition = missilePosition;
}

void Enemy::Update(float deltaTime, const EnemyContext& context)
{
    if (!m_alive || deltaTime <= 0.0f)
    {
        return;
    }

    m_time += deltaTime;
    UpdateAlphaAndScale(deltaTime);

    float desiredSpeed = 180.0f;
    glm::vec3 desiredDirection = ChooseDesiredDirection(context, desiredSpeed);

    // Turn radius now grows with speed like the player's force model. The AI
    // can no longer orbit inside the player at high speed.
    const float requestedTurn = Math::AngleBetween(m_forward, desiredDirection);
    desiredSpeed *= 1.0f - 0.20f * std::clamp(requestedTurn / 1.2f, 0.0f, 1.0f);

    const float lateralAccel = m_advanced ? kAdvancedLateralAccel : kSimpleLateralAccel;
    const float maxTurnRate = m_advanced ? kAdvancedMaxTurnRate : kSimpleMaxTurnRate;
    const float turnRate = std::min(maxTurnRate, lateralAccel / std::max(m_speed, 1.0f));
    m_forward = Math::MoveTowards(m_forward, desiredDirection, turnRate * deltaTime);

    const glm::vec3 flatForward = FlatDirection(m_forward);
    const glm::vec3 flatDesired = FlatDirection(desiredDirection);
    const float turnSign = glm::cross(flatForward, flatDesired).y;
    const float turnAmount = std::clamp(turnSign * 1.7f, -1.0f, 1.0f);
    const float desiredBank = turnAmount * 0.95f;
    m_bankAngle = Math::Damp(m_bankAngle, desiredBank, 3.2f, deltaTime);

    const float targetSpeed = std::clamp(desiredSpeed, 80.0f, 420.0f);
    const float maxSpeedChange =
        (targetSpeed > m_speed ? kEnemyAcceleration : kEnemyDeceleration) * deltaTime;
    m_speed += std::clamp(targetSpeed - m_speed, -maxSpeedChange, maxSpeedChange);
    m_throttle = std::clamp((m_speed - 70.0f) / 350.0f, 0.0f, 1.0f);

    m_position += m_forward * m_speed * deltaTime;

    // Keep the AI from diving through the ground even if the target is below.
    if (m_position.y < context.terrainHeight + 90.0f)
    {
        m_position.y = context.terrainHeight + 90.0f;
        m_forward = glm::normalize(m_forward + glm::vec3(0.0f, 0.45f, 0.0f));
        m_bankAngle *= 0.5f;
    }

    UpdateVisualControls(deltaTime);
}

glm::vec3 Enemy::ChooseDesiredDirection(const EnemyContext& context, float& desiredSpeed)
{
    const glm::vec3 toPlayer = context.playerPosition - m_position;
    const float distance = glm::length(toPlayer);
    const glm::vec3 toPlayerNormalized =
        distance > 0.001f ? toPlayer / distance : glm::vec3(0.0f, 0.0f, -1.0f);
    const float aheadDot = glm::dot(m_forward, toPlayerNormalized);

    glm::vec3 desired = toPlayerNormalized;
    desiredSpeed = 190.0f;
    m_stateLabel = m_advanced ? "ATTACK" : "PURSUIT";

    if (glm::length(glm::vec2(m_position.x, m_position.z)) > context.worldHalfExtent * 0.92f)
    {
        desired = glm::normalize(glm::vec3(-m_position.x, 0.2f, -m_position.z));
        m_stateLabel = "RETURN";
        desiredSpeed = 240.0f;
    }
    else if (m_position.y < context.terrainHeight + 170.0f)
    {
        desired = glm::normalize(m_forward + glm::vec3(0.0f, 1.5f, 0.0f));
        m_stateLabel = "PULL UP";
        desiredSpeed = 260.0f;
    }
    else if (distance < 230.0f)
    {
        const glm::vec3 breakSide = glm::normalize(glm::cross(
            toPlayerNormalized,
            glm::vec3(0.0f, 1.0f, 0.0f)));
        const float sideSign = (m_id % 2 == 0) ? 1.0f : -1.0f;
        desired = glm::normalize(
            m_forward * 0.4f + breakSide * sideSign + glm::vec3(0.0f, 0.35f, 0.0f));
        desiredSpeed = 280.0f;
        m_stateLabel = "OVERSHOOT";
    }
    else if (m_missileThreat)
    {
        const glm::vec3 away = m_position - m_missilePosition;
        const glm::vec3 side = glm::normalize(glm::cross(
            away,
            glm::vec3(0.0f, 1.0f, 0.0f)));
        const float sideSign = (m_id % 2 == 0) ? 1.0f : -1.0f;
        desired = glm::normalize(side * sideSign + m_forward * 0.35f + glm::vec3(0.0f, 0.45f, 0.0f));
        m_stateLabel = "EVADE";
        desiredSpeed = 320.0f;
    }
    else if (!m_advanced)
    {
        // Simple AI: point at the player with only a mild altitude adjustment.
        float climbOffset = std::sin(m_time * 0.55f) * 45.0f;
        if (context.playerPosition.y > m_position.y + 220.0f)
        {
            climbOffset += 80.0f;
        }
        else if (context.playerPosition.y < m_position.y - 220.0f)
        {
            climbOffset -= 80.0f;
        }
        const glm::vec3 aim = context.playerPosition + glm::vec3(0.0f, climbOffset, 0.0f);
        desired = glm::normalize(aim - m_position);
        desiredSpeed = distance > 900.0f ? 240.0f : (distance < 350.0f ? 140.0f : 190.0f);
        m_stateLabel = distance > 900.0f ? "PURSUIT" : "CLOSE IN";
    }
    else
    {
        // Advanced AI: lead pursuit, energy management and a break when overshot.
        const float leadTime = std::clamp(distance / 500.0f, 0.0f, 1.8f);
        const glm::vec3 leadPoint = context.playerPosition + context.playerVelocity * leadTime;
        const glm::vec3 leadDirection = glm::normalize(leadPoint - m_position);

        if (distance < 350.0f || (aheadDot < -0.25f && distance < 850.0f))
        {
            const glm::vec3 breakSide = glm::normalize(glm::cross(
                toPlayerNormalized,
                glm::vec3(0.0f, 1.0f, 0.0f)));
            const float sideSign = (m_id % 2 == 0) ? 1.0f : -1.0f;
            desired = glm::normalize(
                breakSide * sideSign + glm::vec3(0.0f, 0.55f, 0.0f) - toPlayerNormalized * 0.25f);
            desiredSpeed = 280.0f;
            m_stateLabel = "BREAK";
        }
        else if (distance > 2200.0f || aheadDot < -0.45f)
        {
            desired = leadDirection;
            desiredSpeed = 300.0f;
            m_stateLabel = "INTERCEPT";
        }
        else
        {
            desired = leadDirection;
            const float aimError = Math::AngleBetween(m_forward, toPlayerNormalized);
            desiredSpeed =
                aimError < 0.35f ? (distance < 500.0f ? 130.0f : 210.0f) : 280.0f;
            m_stateLabel = "ATTACK";
        }
    }

    if (glm::dot(desired, desired) < 0.0001f)
    {
        desired = m_forward;
    }

    return glm::normalize(desired);
}

void Enemy::UpdateAlphaAndScale(float deltaTime)
{
    m_spawnFade = std::clamp(m_spawnFade + deltaTime * 0.55f, 0.0f, 1.0f);

    if (m_stealth)
    {
        const float pulse = 0.5f + 0.5f * std::sin(m_time * 1.45f + m_stealthPhase);
        m_stealthAmount = 0.06f + 0.30f * pulse;
    }
    else
    {
        //수정된 부분
        m_stealthAmount = m_manualAlpha;
    }

    const float scalePulse = 1.0f + m_scalePulse * 0.22f * std::sin(m_time * 1.2f + m_scalePhase);
    m_baseScale = (m_baseScale < 0.01f) ? 1.0f : m_baseScale;
    m_currentScale = m_baseScale * scalePulse;
}

void Enemy::UpdateVisualControls(float deltaTime)
{
    m_visualPitch = std::clamp(m_forward.y * 2.5f, -1.0f, 1.0f);
    m_visualRoll = std::clamp(m_bankAngle / 0.95f, -1.0f, 1.0f);
    m_visualYaw = std::clamp(m_bankAngle * 0.8f, -1.0f, 1.0f);
    m_visual.SetControls(
        m_visualPitch,
        m_visualRoll,
        m_visualYaw,
        m_throttle,
        false,
        deltaTime);
}

void Enemy::TakeDamage(float damage)
{
    if (!m_alive)
    {
        return;
    }

    m_health -= damage;
    if (m_health <= 0.0f)
    {
        m_health = 0.0f;
        m_alive = false;
    }
}

glm::mat4 Enemy::VisualTransform() const
{
    const glm::quat heading = HeadingOrientation();
    glm::mat4 transform = glm::translate(glm::mat4(1.0f), m_position);
    transform *= glm::mat4_cast(heading);
    transform = glm::rotate(transform, m_bankAngle, glm::vec3(0.0f, 0.0f, 1.0f));
    transform = glm::scale(transform, glm::vec3(m_currentScale));
    return transform;
}

glm::quat Enemy::HeadingOrientation() const
{
    return Math::LookRotation(m_forward, glm::vec3(0.0f, 1.0f, 0.0f));
}

float Enemy::DisplayScale() const
{
    return m_currentScale;
}

float Enemy::HitRadius() const
{
    return 7.0f * m_currentScale;
}

float Enemy::Alpha() const
{
    return m_spawnFade * m_stealthAmount;
}

void Enemy::Draw(
    Shader& shader,
    const Mesh& unitCube,
    bool cockpitView,
    bool selected) const
{
    (void)selected;

    const float alpha = Alpha();
    shader.SetFloat("uAlpha", alpha);
    m_visual.Draw(shader, unitCube, VisualTransform(), alpha, cockpitView);
}
