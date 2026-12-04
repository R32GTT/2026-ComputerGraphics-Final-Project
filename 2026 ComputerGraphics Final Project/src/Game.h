#pragma once

#include "AircraftVisual.h"
#include "Camera.h"
#include "Enemy.h"
#include "FlightModel.h"
#include "Hud.h"
#include "Mesh.h"
#include "ParticleSystem.h"
#include "Shader.h"
#include "Terrain.h"

#include <glm/glm.hpp>

#include <random>
#include <string>
#include <vector>

class Input;

struct Bullet
{
    glm::vec3 position{0.0f};
    glm::vec3 previousPosition{0.0f};
    glm::vec3 velocity{0.0f};
    float life = 1.0f;
};

struct Missile
{
    glm::vec3 position{0.0f};
    glm::vec3 previousPosition{0.0f};
    glm::vec3 velocity{0.0f};
    float speed = 250.0f;
    float life = 8.0f;
    float trailTimer = 0.0f;
    int targetId = -1;
    bool alive = true;
};

struct Player
{
    AircraftState flight;
    AircraftVisual visual;
    bool alive = true;
    bool gearDown = true;
    float respawnTimer = 0.0f;
    float gunCooldown = 0.0f;
    float missileCooldown = 0.0f;
    int missileAmmo = 8;
};

class Game
{
public:
    void Initialize(int width, int height);
    void Update(
        float deltaTime,
        const Input& input,
        const glm::vec2& mouseDelta,
        bool mouseControl,
        int width,
        int height);
    void RenderScene(int width, int height);
    void RenderShadowCasters(const glm::mat4& lightViewProjection);
    void RenderGeometry(int width, int height); 
    void RenderForward(int width, int height); 
    void RenderHud(int width, int height, bool paused);
    void Reset();
    glm::vec3 LightDirection() const;
    glm::vec3 FogColor() const;
    float FogDensity() const; 
    const Camera& GetCamera() const { return m_camera; } 

private:
    void UpdatePlayer(
        const Input& input,
        const glm::vec2& mouseDelta,
        bool mouseControl,
        float deltaTime);
    void UpdateEnemies(float deltaTime);
    void UpdateBullets(float deltaTime);
    void UpdateMissiles(float deltaTime);
    void UpdateCamera(float deltaTime, int width, int height);

    void FireGun();
    void FireMissile();
    void DamageEnemy(Enemy& enemy, float damage, const glm::vec3& hitPosition);
    void PlayerCrash();
    void RespawnPlayer();
    void SpawnInitialEnemies();
    void SpawnEnemy();
    void SelectNextTarget();
    void ValidateTarget();
    Enemy* FindTarget();
    const Enemy* FindTarget() const;
    
    void SetupForwardShader();

    void EmitEngineParticles(
        const glm::mat4& transform,
        const glm::vec3& velocity,
        float throttle,
        float scale,
        float deltaTime);
    void EmitPlayerEffects(float deltaTime);
    void DrawProjectiles(Shader& shader);

    void DrawPlayer(Shader& shader);
    void DrawOpaqueEnemies(Shader& shader);
    void DrawTransparentEnemies(Shader& shader);
    void DrawWorld(Shader& shader);

    void DrawTargetBoxes(const glm::vec2& screenCenter, float uiScale);
    void DrawTargetInfo(float uiScale);
    void DrawRadar(float uiScale);
    void DrawWarnings(float uiScale);
    void DrawPauseOverlay(bool paused, float uiScale);
    void DrawHelpOverlay(float uiScale);

    bool WorldToScreen(
        const glm::vec3& worldPosition,
        glm::vec2& screenPosition,
        float& depth) const;

    glm::vec3 SafeSpawnPoint() const;
    void AddMessage(const std::string& message, float duration = 2.5f);

    Terrain m_terrain;
    Shader m_modelShader;
    Shader m_gbufferShader;
    Shader m_shadowShader;
    Mesh m_unitCube;
    ParticleSystem m_particles;
    Hud m_hud;
    Camera m_camera;

    Player m_player;
    std::vector<Enemy> m_enemies;
    std::vector<Bullet> m_bullets;
    std::vector<Missile> m_missiles;

    int m_nextEnemyId = 1;
    int m_targetId = -1;
    int m_score = 0;
    int m_kills = 0;
    float m_spawnTimer = 0.0f;
    float m_elapsedTime = 0.0f;
    float m_messageTimer = 0.0f;
    std::string m_message;

    bool m_cockpitView = false;
    bool m_helpVisible = false;
    bool m_cameraInitialized = false;
    int m_hudWidth = 1280;
    int m_hudHeight = 720;

    glm::vec3 m_cameraPosition{0.0f};
    glm::vec3 m_cameraTarget{0.0f};
    glm::vec3 m_cameraUp{0.0f, 1.0f, 0.0f};
    glm::vec3 m_crashPosition{0.0f};

    glm::vec2 m_mouseStick{0.0f};
    float m_gunSide = 1.0f;
    std::mt19937 m_random{2026};
};
