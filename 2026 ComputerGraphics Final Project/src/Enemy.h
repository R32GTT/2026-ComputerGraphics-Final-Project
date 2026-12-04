#pragma once

#include "AircraftVisual.h"
#include "FlightModel.h"
#include "Mesh.h"
#include "Shader.h"

#include <memory>
#include <string>

struct EnemyContext
{
    glm::vec3 playerPosition{0.0f};
    glm::vec3 playerVelocity{0.0f};
    bool missileThreat = false;
    glm::vec3 missilePosition{0.0f};
    float terrainHeight = 0.0f;
    float worldHalfExtent = 6000.0f;
};

class Enemy
{
public:
    void Spawn(int id, bool advanced, const glm::vec3& position, const glm::vec3& initialDirection);
    void SetModel(std::shared_ptr<const Model> model);
    void SetStealth(bool stealth, float phaseOffset);
    void SetScalePulse(float baseScale, bool pulse, float phaseOffset);

    //SetAlpha함수 선언
    void SetAlpha(float alpha);


    void Update(float deltaTime, const EnemyContext& context);
    void Draw(
        Shader& shader,
        const Mesh& unitCube,
        bool cockpitView,
        bool selected) const;

    glm::mat4 VisualTransform() const;
    glm::vec3 Forward() const { return m_forward; }
    glm::vec3 Position() const { return m_position; }
    glm::quat HeadingOrientation() const;
    float DisplayScale() const;
    float HitRadius() const;
    float Alpha() const;
    float Health() const { return m_health; }
    float Speed() const { return m_speed; }
    float Throttle() const { return m_throttle; }
    bool IsAlive() const { return m_alive; }
    bool IsAdvanced() const { return m_advanced; }
    bool IsStealth() const { return m_stealth; }
    int Id() const { return m_id; }
    const char* StateLabel() const { return m_stateLabel; }
    void SetMissileThreat(bool threatened, const glm::vec3& missilePosition);

    void TakeDamage(float damage);
    void Kill() { m_alive = false; }

private:
    glm::vec3 ChooseDesiredDirection(const EnemyContext& context, float& desiredSpeed);
    void UpdateAlphaAndScale(float deltaTime);
    void UpdateVisualControls(float deltaTime);

    //사용자가 설정한 알파값을 저장하기 위한 변수
    float m_manualAlpha = 1.0f;

    int m_id = -1;
    bool m_advanced = false;
    bool m_alive = true;

    glm::vec3 m_position{0.0f, 800.0f, 0.0f};
    glm::vec3 m_forward{0.0f, 0.0f, -1.0f};
    float m_speed = 180.0f;
    float m_throttle = 0.7f;
    float m_bankAngle = 0.0f;
    float m_time = 0.0f;
    const char* m_stateLabel = "PURSUIT";

    float m_health = 100.0f;
    float m_spawnFade = 0.0f;
    float m_stealthAmount = 1.0f;
    bool m_stealth = false;
    float m_stealthPhase = 0.0f;

    float m_baseScale = 1.0f;
    float m_scalePulse = 0.0f;
    float m_scalePhase = 0.0f;
    float m_currentScale = 1.0f;

    bool m_missileThreat = false;
    glm::vec3 m_missilePosition{0.0f};

    AircraftVisual m_visual;
    float m_visualPitch = 0.0f;
    float m_visualRoll = 0.0f;
    float m_visualYaw = 0.0f;
};
