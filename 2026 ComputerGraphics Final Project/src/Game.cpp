#include "Game.h"

#include "Assets.h"
#include "Input.h"
#include "MathUtils.h"

#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <utility>

namespace
{
    const glm::vec3 kFogColor(0.018f, 0.055f, 0.12f);
    const glm::vec3 kLightDirection = glm::normalize(glm::vec3(0.35f, 0.82f, 0.42f));
    constexpr float kOpaqueAlphaThreshold = 0.995f;
    constexpr float kFogDensity = 0.00011f;
    constexpr float kPlayerCollisionRadius = 7.0f;
    constexpr float kTerrainCollisionHeight = 5.0f;
    constexpr float kBulletSpeed = 1200.0f;
    constexpr float kBulletDamage = 30.0f;
    constexpr float kMissileDamage = 200.0f;

    glm::vec3 NormalizeOr(const glm::vec3& value, const glm::vec3& fallback)
    {
        const float lengthSquared = glm::dot(value, value);
        return lengthSquared > 0.000001f ? value / std::sqrt(lengthSquared) : fallback;
    }

    glm::vec3 FlatForward(const glm::vec3& forward)
    {
        return NormalizeOr(glm::vec3(forward.x, 0.0f, forward.z), glm::vec3(0.0f, 0.0f, -1.0f));
    }
}

void Game::Initialize(int width, int height)
{
    m_modelShader.LoadFromFiles(
        Assets::Get("shaders/basic.vert").string(),
        Assets::Get("shaders/basic.frag").string());
    m_gbufferShader.LoadFromFiles(
        Assets::Get("shaders/basic.vert").string(),
        Assets::Get("shaders/gbuffer.frag").string());
    m_shadowShader.LoadFromFiles(
        Assets::Get("shaders/basic.vert").string(),
        Assets::Get("shaders/shadow_depth.frag").string());

    m_skybox.Initialize();
    m_unitCube = Mesh::CreateCube(1.0f);
    m_terrain.Initialize();
    m_particles.Initialize();
    m_hud.Initialize();

    m_playerModel = m_models.Load("models/su27/su27b.fbx");
    m_enemyModel = m_playerModel;

    m_player.visual.ConfigurePlayer();
    m_player.visual.SetModel(m_playerModel);

    Reset();
    UpdateCamera(1.0f / 60.0f, width, height, false);
}

void Game::Reset()
{
    m_enemies.clear();
    m_bullets.clear();
    m_missiles.clear();

    m_nextEnemyId = 1;
    m_targetId = -1;
    m_score = 0;
    m_kills = 0;
    m_spawnTimer = 0.0f;
    m_elapsedTime = 0.0f;
    m_messageTimer = 0.0f;
    m_message.clear();
    m_cameraRig.Reset();
    m_helpVisible = false;
    m_gunSide = 1.0f;
    m_mouseStick = glm::vec2(0.0f);

    FlightModel::Reset(
        m_player.flight,
        glm::vec3(0.0f, 900.0f, 1800.0f),
        0.0f,
        210.0f);
    m_player.alive = true;
    m_player.gearDown = true;
    m_player.respawnTimer = 0.0f;
    m_player.gunCooldown = 0.0f;
    m_player.missileCooldown = 0.0f;
    m_player.missileAmmo = 8;
    m_player.visual.SetControls(0.0f, 0.0f, 0.0f, 0.65f, true, 0.016f);

    //알파값 및 스케일값 초기화
    //기존 R키를 눌러 게임을 재시작했을 때 수동 설정 상태를 초기화하기 위한 코드
    m_enemyAlpha = 1.0f;
    m_enemyScale = 1.0f;

    m_manualAlphaEnabled = false;
    m_manualScaleEnabled = false;

    SpawnInitialEnemies();
    ValidateTarget();
    AddMessage("ENGAGE HOSTILES - PRESS H FOR CONTROLS", 5.0f);
}

void Game::SpawnInitialEnemies()
{
    const glm::vec3 base(0.0f, 900.0f, 1800.0f);
    const glm::vec3 offsets[] = {
        glm::vec3(0.0f, 0.0f, -1400.0f),
        glm::vec3(500.0f, 200.0f, -2000.0f),
        glm::vec3(-1000.0f, 300.0f, -2200.0f),
        glm::vec3(900.0f, 600.0f, -2600.0f),
        glm::vec3(0.0f, 700.0f, -3000.0f),
        glm::vec3(-1600.0f, -200.0f, -2600.0f),
    };

    for (const glm::vec3& offset : offsets)
    {
        glm::vec3 position = base + offset;
        position.y = std::max(
            position.y,
            m_terrain.SurfaceHeightAt(position.x, position.z) + 300.0f);

        const int id = m_nextEnemyId++;
        const bool advanced = (id % 2) == 0;
        glm::vec3 direction = NormalizeOr(base - position, glm::vec3(0.0f, 0.0f, -1.0f));

        Enemy enemy;
        enemy.Spawn(id, advanced, position, direction);
        enemy.SetModel(m_enemyModel);
        if ((id % 3) == 0)
        {
            enemy.SetStealth(true, static_cast<float>(id) * 1.7f);
        }
        if ((id % 5) == 0)
        {
            enemy.SetScalePulse(2.0f, true, static_cast<float>(id) * 0.9f);
        }
        m_enemies.push_back(std::move(enemy));
    }
}

void Game::SpawnEnemy()
{
    std::uniform_real_distribution<float> angleDistribution(0.0f, Math::TwoPi);
    std::uniform_real_distribution<float> distanceDistribution(1800.0f, 3400.0f);
    std::uniform_real_distribution<float> heightDistribution(-300.0f, 700.0f);
    std::uniform_real_distribution<float> phaseDistribution(0.0f, Math::TwoPi);

    const glm::vec3 anchor = m_player.alive ? m_player.flight.position : m_crashPosition;
    const float angle = angleDistribution(m_random);
    const float distance = distanceDistribution(m_random);

    glm::vec3 position = anchor + glm::vec3(
        std::cos(angle) * distance,
        heightDistribution(m_random),
        std::sin(angle) * distance);
    position.y = std::max(
        position.y,
        m_terrain.SurfaceHeightAt(position.x, position.z) + 250.0f);

    const int id = m_nextEnemyId++;
    const bool advanced = (id % 2) == 0;
    glm::vec3 direction = NormalizeOr(anchor - position, glm::vec3(0.0f, 0.0f, -1.0f));

    Enemy enemy;
    enemy.Spawn(id, advanced, position, direction);
    enemy.SetModel(m_enemyModel);
    if ((id % 3) == 0)
    {
        enemy.SetStealth(true, phaseDistribution(m_random));
    }
    if ((id % 5) == 0)
    {
        enemy.SetScalePulse(2.0f, true, phaseDistribution(m_random));
    }

    //기존적과 새로 등장하는 적들에게 적용하기 위한 코드
    //추가: 알파값 수동 설정 적용
    if (m_manualAlphaEnabled)
    {
        enemy.SetAlpha(m_enemyAlpha);
    }

    //추가: 스케일값 수동 설정 적용
    if (m_manualScaleEnabled)
    {
        enemy.SetScalePulse(m_enemyScale, false, 0.0f);
    }

    m_enemies.push_back(std::move(enemy));
    m_spawnTimer = 3.0f;
    AddMessage("NEW HOSTILE CONTACT", 2.0f);
}

void Game::Update(
    float deltaTime,
    const Input& input,
    const glm::vec2& mouseDelta,
    bool mouseControl,
    int width,
    int height)
{
    if (deltaTime <= 0.0f)
    {
        return;
    }

    m_elapsedTime += deltaTime;

    if (input.WasKeyPressed(GLFW_KEY_R))
    {
        Reset();
        UpdateCamera(deltaTime, width, height, false);
        return;
    }

    if (input.WasKeyPressed(GLFW_KEY_H))
    {
        m_helpVisible = !m_helpVisible;
    }
    if (input.WasKeyPressed(GLFW_KEY_C))
    {
        m_cameraRig.ToggleCockpit();
        AddMessage(m_cameraRig.IsCockpit() ? "COCKPIT VIEW" : "CHASE VIEW", 1.5f);
    }
    if (input.WasKeyPressed(GLFW_KEY_G))
    {
        m_player.gearDown = !m_player.gearDown;
        AddMessage(m_player.gearDown ? "LANDING GEAR DOWN" : "LANDING GEAR UP", 1.5f);
    }
    if (input.WasKeyPressed(GLFW_KEY_TAB) || input.WasKeyPressed(GLFW_KEY_T))
    {
        SelectNextTarget();
    }

    //알파값 감소 및 증가
    //적의 알파값 조절
    const bool alphaDown = input.WasKeyPressed(GLFW_KEY_1);

    const bool alphaUp = input.WasKeyPressed(GLFW_KEY_2);

    if (alphaDown || alphaUp)
    {
        if (alphaDown)
            m_enemyAlpha -= 0.1f;

        if (alphaUp)
            m_enemyAlpha += 0.1f;

        m_enemyAlpha = std::clamp(m_enemyAlpha, 0.0f, 1.0f);

        m_manualAlphaEnabled = true;

        for (Enemy& enemy : m_enemies)
        {
            if (enemy.IsAlive())
            {
                enemy.SetAlpha(m_enemyAlpha);
            }
        }

        char buffer[64];

        std::snprintf(buffer, sizeof(buffer), "ENEMY ALPHA : %.2f", m_enemyAlpha);

        //기존에 구현된 기능을 활용하여 변경된 알파값을 화면에 2초 동안 출력하기 위한 코드
        AddMessage(buffer, 2.0f);
    }

    //적의 스케일 값 조절
    const bool scaleDown = input.WasKeyPressed(GLFW_KEY_3);
    const bool scaleUp = input.WasKeyPressed(GLFW_KEY_4);

    if (scaleDown || scaleUp)
    {
        if (scaleDown)
            m_enemyScale -= 0.25f;

        if (scaleUp)
            m_enemyScale += 0.25f;

        m_enemyScale = std::clamp(m_enemyScale, 0.5f, 3.0f);

        m_manualScaleEnabled = true;

        for (Enemy& enemy : m_enemies)
        {
            if (enemy.IsAlive())
            {
                enemy.SetScalePulse(m_enemyScale, false, 0.0f);
            }
        }

        char buffer[64];

        std::snprintf(buffer, sizeof(buffer), "ENEMY SCALE : %.2f", m_enemyScale);

        AddMessage(buffer, 2.0f);
    }



    if (mouseControl)
    {
        m_mouseStick.x += -mouseDelta.y * 0.006f;
        m_mouseStick.y += mouseDelta.x * 0.006f;
        m_mouseStick.x = std::clamp(m_mouseStick.x, -1.0f, 1.0f);
        m_mouseStick.y = std::clamp(m_mouseStick.y, -1.0f, 1.0f);
    }
    m_mouseStick.x = Math::Damp(m_mouseStick.x, 0.0f, 2.2f, deltaTime);
    m_mouseStick.y = Math::Damp(m_mouseStick.y, 0.0f, 2.2f, deltaTime);

    const float throttleInput =
        (input.IsKeyDown(GLFW_KEY_LEFT_SHIFT) || input.IsKeyDown(GLFW_KEY_RIGHT_SHIFT) ? 1.0f : 0.0f) -
        (input.IsKeyDown(GLFW_KEY_LEFT_CONTROL) || input.IsKeyDown(GLFW_KEY_RIGHT_CONTROL) ? 1.0f : 0.0f);

    if (m_player.alive)
    {
        const float keyboardPitch =
            (input.IsKeyDown(GLFW_KEY_S) ? 1.0f : 0.0f) -
            (input.IsKeyDown(GLFW_KEY_W) ? 1.0f : 0.0f);
        const float keyboardRoll =
            (input.IsKeyDown(GLFW_KEY_D) ? 1.0f : 0.0f) -
            (input.IsKeyDown(GLFW_KEY_A) ? 1.0f : 0.0f);
        const float keyboardYaw =
            (input.IsKeyDown(GLFW_KEY_Q) ? 1.0f : 0.0f) -
            (input.IsKeyDown(GLFW_KEY_E) ? 1.0f : 0.0f);

        const float pitch = std::clamp(keyboardPitch + m_mouseStick.x, -1.0f, 1.0f);
        const float roll = std::clamp(keyboardRoll + m_mouseStick.y, -1.0f, 1.0f);
        const float yaw = std::clamp(keyboardYaw, -1.0f, 1.0f);

        FlightModel::Update(
            m_player.flight,
            pitch,
            roll,
            yaw,
            throttleInput,
            deltaTime);

        m_player.visual.SetControls(
            m_player.flight.pitchControl,
            m_player.flight.rollControl,
            m_player.flight.yawControl,
            m_player.flight.throttle,
            m_player.gearDown,
            deltaTime);

        m_player.gunCooldown = std::max(0.0f, m_player.gunCooldown - deltaTime);
        m_player.missileCooldown = std::max(0.0f, m_player.missileCooldown - deltaTime);

        if (input.IsMouseButtonDown(GLFW_MOUSE_BUTTON_LEFT) ||
            input.IsKeyDown(GLFW_KEY_F))
        {
            FireGun();
        }

        if (input.WasMouseButtonPressed(GLFW_MOUSE_BUTTON_RIGHT) ||
            input.WasKeyPressed(GLFW_KEY_SPACE))
        {
            FireMissile();
        }

        EmitPlayerEffects(deltaTime);

        const float ground = m_terrain.SurfaceHeightAt(
            m_player.flight.position.x,
            m_player.flight.position.z);
        if (m_player.flight.position.y < ground + kTerrainCollisionHeight)
        {
            PlayerCrash();
        }
    }
    else
    {
        m_player.respawnTimer -= deltaTime;
        if (m_player.respawnTimer <= 0.0f)
        {
            RespawnPlayer();
        }
    }

    UpdateEnemies(deltaTime);
    UpdateBullets(deltaTime);
    UpdateMissiles(deltaTime);

    if (m_player.alive)
    {
        for (Enemy& enemy : m_enemies)
        {
            if (!enemy.IsAlive())
            {
                continue;
            }

            const float collisionDistance = enemy.HitRadius() + kPlayerCollisionRadius;
            if (glm::distance(m_player.flight.position, enemy.Position()) < collisionDistance)
            {
                m_particles.SpawnExplosion(m_player.flight.position, 2.5f);
                DamageEnemy(enemy, 1000.0f, enemy.Position());
                PlayerCrash();
                break;
            }
        }
    }

    m_enemies.erase(
        std::remove_if(
            m_enemies.begin(),
            m_enemies.end(),
            [](const Enemy& enemy) { return !enemy.IsAlive(); }),
        m_enemies.end());

    ValidateTarget();

    m_particles.Update(deltaTime);
    m_spawnTimer -= deltaTime;
    const int aliveEnemies = static_cast<int>(m_enemies.size());
    if (aliveEnemies < 6 && m_spawnTimer <= 0.0f)
    {
        SpawnEnemy();
    }

    if (m_messageTimer > 0.0f)
    {
        m_messageTimer -= deltaTime;
    }

    UpdateCamera(
        deltaTime,
        width,
        height,
        input.IsKeyDown(GLFW_KEY_LEFT_ALT));
}

void Game::UpdateEnemies(float deltaTime)
{
    for (Enemy& enemy : m_enemies)
    {
        if (!enemy.IsAlive())
        {
            continue;
        }

        EnemyContext context;
        context.playerPosition = m_player.alive ? m_player.flight.position : m_crashPosition;
        context.playerVelocity = m_player.alive ? m_player.flight.velocity : glm::vec3(0.0f);
        context.terrainHeight = m_terrain.SurfaceHeightAt(enemy.Position().x, enemy.Position().z);
        context.worldHalfExtent = m_terrain.HalfExtent();

        for (const Missile& missile : m_missiles)
        {
            if (!missile.alive || missile.targetId != enemy.Id())
            {
                continue;
            }
            if (glm::distance(missile.position, enemy.Position()) < 1800.0f)
            {
                context.missileThreat = true;
                context.missilePosition = missile.position;
                break;
            }
        }

        enemy.Update(deltaTime, context);

        EmitEngineParticles(
            enemy.VisualTransform(),
            enemy.Forward() * enemy.Speed(),
            enemy.Throttle(),
            enemy.DisplayScale(),
            deltaTime);
    }
}

void Game::UpdateBullets(float deltaTime)
{
    for (Bullet& bullet : m_bullets)
    {
        if (bullet.life <= 0.0f)
        {
            continue;
        }

        bullet.previousPosition = bullet.position;
        bullet.position += bullet.velocity * deltaTime;
        bullet.life -= deltaTime;

        bool dead = bullet.life <= 0.0f;
        float hitTime = 1.0f;
        Enemy* hitEnemy = nullptr;

        if (!dead)
        {
            for (Enemy& enemy : m_enemies)
            {
                if (!enemy.IsAlive())
                {
                    continue;
                }

                float candidateTime = 0.0f;
                if (Math::SegmentSphere(
                        bullet.previousPosition,
                        bullet.position,
                        enemy.Position(),
                        enemy.HitRadius(),
                        candidateTime) &&
                    candidateTime < hitTime)
                {
                    hitTime = candidateTime;
                    hitEnemy = &enemy;
                }
            }
        }

        if (hitEnemy != nullptr)
        {
            const glm::vec3 hitPosition = glm::mix(
                bullet.previousPosition,
                bullet.position,
                hitTime);
            DamageEnemy(*hitEnemy, kBulletDamage, hitPosition);
            dead = true;
        }

        if (!dead)
        {
            const float ground = m_terrain.SurfaceHeightAt(
                bullet.position.x,
                bullet.position.z);
            if (bullet.position.y < ground + 0.3f)
            {
                m_particles.SpawnExplosion(bullet.position, 0.3f);
                dead = true;
            }
        }

        if (!dead && glm::length(glm::vec2(bullet.position.x, bullet.position.z)) > 18000.0f)
        {
            dead = true;
        }

        if (dead)
        {
            bullet.life = 0.0f;
        }
    }

    m_bullets.erase(
        std::remove_if(
            m_bullets.begin(),
            m_bullets.end(),
            [](const Bullet& bullet) { return bullet.life <= 0.0f; }),
        m_bullets.end());
}

void Game::UpdateMissiles(float deltaTime)
{
    for (Missile& missile : m_missiles)
    {
        if (!missile.alive)
        {
            continue;
        }

        missile.life -= deltaTime;
        if (missile.life <= 0.0f)
        {
            missile.alive = false;
            continue;
        }

        Enemy* target = nullptr;
        for (Enemy& enemy : m_enemies)
        {
            if (enemy.IsAlive() && enemy.Id() == missile.targetId)
            {
                target = &enemy;
                break;
            }
        }

        missile.guidanceDelay = std::max(0.0f, missile.guidanceDelay - deltaTime);

        glm::vec3 direction = NormalizeOr(missile.velocity, glm::vec3(0.0f, 0.0f, -1.0f));
        if (target == nullptr)
        {
            if (missile.fuseTimer < 0.0f)
            {
                missile.fuseTimer = 0.6f;
            }
        }
        else
        {
            missile.speed = std::min(650.0f, missile.speed + 220.0f * deltaTime);
            if (missile.guidanceDelay <= 0.0f && missile.guidanceTime > 0.0f)
            {
                const glm::vec3 predicted = target->Position() +
                    target->Forward() * target->Speed() * 0.22f;
                const glm::vec3 desired = NormalizeOr(
                    predicted - missile.position,
                    direction);
                if (glm::dot(direction, desired) < 0.55f)
                {
                    missile.targetId = -1;
                    missile.fuseTimer = 0.5f;
                }
                else
                {
                    direction = Math::MoveTowards(direction, desired, 1.4f * deltaTime);
                    missile.guidanceTime -= deltaTime;
                    if (missile.guidanceTime <= 0.0f)
                    {
                        missile.fuseTimer = 0.5f;
                    }
                }
            }
            missile.velocity = direction * missile.speed;
        }

        missile.previousPosition = missile.position;
        missile.position += missile.velocity * deltaTime;

        if (missile.fuseTimer >= 0.0f)
        {
            missile.fuseTimer -= deltaTime;
            if (missile.fuseTimer <= 0.0f)
            {
                m_particles.SpawnExplosion(missile.position, 1.0f);
                missile.alive = false;
                continue;
            }
        }

        missile.trailTimer -= deltaTime;
        if (missile.trailTimer <= 0.0f)
        {
            missile.trailTimer = 0.018f;
            m_particles.Spawn(
                missile.position,
                -missile.velocity * 0.02f + glm::vec3(0.0f, 1.0f, 0.0f),
                glm::vec3(4.0f, 3.3f, 2.2f),
                glm::vec3(0.1f, 0.12f, 0.16f),
                1.0f,
                0.4f,
                0.65f,
                1.0f,
                -0.4f);
        }

        float hitTime = 1.0f;
        bool hit = false;
        if (target != nullptr &&
            Math::SegmentSphere(
                missile.previousPosition,
                missile.position,
                target->Position(),
                target->HitRadius() + 25.0f,
                hitTime))
        {
            m_particles.SpawnExplosion(missile.position, 1.8f);
            DamageEnemy(*target, kMissileDamage, missile.position);
            hit = true;
        }

        if (!hit && target != nullptr &&
            glm::distance(missile.position, target->Position()) < target->HitRadius() + 28.0f)
        {
            m_particles.SpawnExplosion(missile.position, 1.8f);
            DamageEnemy(*target, kMissileDamage, missile.position);
            hit = true;
        }

        if (!hit)
        {
            const float ground = m_terrain.SurfaceHeightAt(
                missile.position.x,
                missile.position.z);
            if (missile.position.y < ground + 0.4f)
            {
                m_particles.SpawnExplosion(missile.position, 1.2f);
                hit = true;
            }
        }

        if (!hit && glm::length(glm::vec2(missile.position.x, missile.position.z)) > 18000.0f)
        {
            hit = true;
        }

        if (hit)
        {
            missile.alive = false;
        }
    }

    m_missiles.erase(
        std::remove_if(
            m_missiles.begin(),
            m_missiles.end(),
            [](const Missile& missile) { return !missile.alive; }),
        m_missiles.end());
}

void Game::FireGun()
{
    if (!m_player.alive || m_player.gunCooldown > 0.0f)
    {
        return;
    }

    m_player.gunCooldown = 0.055f;

    const glm::vec3 forward = FlightModel::Forward(m_player.flight);
    const glm::vec3 muzzle = m_player.flight.position +
        m_player.flight.orientation * glm::vec3(m_gunSide * 2.2f, -0.35f, -4.0f);
    m_gunSide = -m_gunSide;

    std::uniform_real_distribution<float> spread(-0.0025f, 0.0025f);

    Bullet bullet;
    bullet.position = muzzle;
    bullet.previousPosition = muzzle;
    bullet.velocity =
        forward * kBulletSpeed +
        m_player.flight.velocity +
        glm::vec3(spread(m_random), spread(m_random), spread(m_random));
    bullet.life = 1.2f;
    m_bullets.push_back(bullet);

    m_particles.Spawn(
        muzzle,
        forward * 12.0f,
        glm::vec3(10.0f, 6.0f, 2.0f),
        glm::vec3(1.5f, 0.2f, 0.0f),
        1.2f,
        0.4f,
        0.08f,
        1.0f,
        0.0f);
}

void Game::FireMissile()
{
    if (!m_player.alive || m_player.missileCooldown > 0.0f || m_player.missileAmmo <= 0)
    {
        return;
    }

    Enemy* target = FindTarget();
    if (target == nullptr)
    {
        AddMessage("NO TARGET FOR MISSILE", 1.5f);
        return;
    }

    const glm::vec3 forward = FlightModel::Forward(m_player.flight);
    Missile missile;
    missile.position = m_player.flight.position +
        m_player.flight.orientation * glm::vec3(m_gunSide * 1.8f, -1.2f, -1.0f);
    missile.previousPosition = missile.position;
    missile.velocity = forward * 200.0f + m_player.flight.velocity;
    missile.speed = glm::length(missile.velocity);
    missile.life = 8.0f;
    missile.guidanceDelay = 0.3f;
    missile.guidanceTime = 3.0f;
    missile.fuseTimer = -1.0f;
    missile.targetId = target->Id();
    missile.trailTimer = 0.0f;
    m_missiles.push_back(missile);

    m_player.missileAmmo -= 1;
    m_player.missileCooldown = 0.9f;
    m_gunSide = -m_gunSide;

    m_particles.Spawn(
        missile.position,
        -forward * 12.0f,
        glm::vec3(6.0f, 3.0f, 1.0f),
        glm::vec3(0.5f, 0.1f, 0.0f),
        1.4f,
        0.5f,
        0.2f,
        1.0f,
        0.0f);

    AddMessage("MISSILE AWAY", 1.5f);
}

void Game::DamageEnemy(Enemy& enemy, float damage, const glm::vec3& hitPosition)
{
    if (!enemy.IsAlive())
    {
        return;
    }

    enemy.TakeDamage(damage);
    if (!enemy.IsAlive())
    {
        m_particles.SpawnExplosion(enemy.Position(), 1.6f * std::max(enemy.DisplayScale(), 0.5f));
        m_score += enemy.IsAdvanced() ? 200 : 100;
        m_kills += 1;
        m_spawnTimer = 2.4f;
        AddMessage(enemy.IsAdvanced() ? "ADVANCED HOSTILE DESTROYED" : "HOSTILE DESTROYED", 2.0f);
        if (m_targetId == enemy.Id())
        {
            m_targetId = -1;
        }
    }
    else
    {
        m_particles.Spawn(
            hitPosition,
            glm::vec3(0.0f, 8.0f, 0.0f),
            glm::vec3(6.0f, 4.0f, 1.5f),
            glm::vec3(0.3f, 0.05f, 0.0f),
            0.9f,
            0.2f,
            0.2f,
            1.0f,
            1.0f);
    }
}

void Game::PlayerCrash()
{
    if (!m_player.alive)
    {
        return;
    }

    m_player.alive = false;
    m_player.respawnTimer = 3.0f;
    m_crashPosition = m_player.flight.position;
    m_particles.SpawnExplosion(m_crashPosition, 3.0f);
    AddMessage("AIRCRAFT LOST - RESPAWNING", 3.0f);
    m_mouseStick = glm::vec2(0.0f);
}

void Game::RespawnPlayer()
{
    const glm::vec3 spawn = SafeSpawnPoint();
    FlightModel::Reset(m_player.flight, spawn, 0.0f, 210.0f);
    m_player.alive = true;
    m_player.gearDown = true;
    m_player.respawnTimer = 0.0f;
    m_player.gunCooldown = 0.0f;
    m_player.missileCooldown = 0.0f;
    m_player.missileAmmo = 8;
    m_player.visual.SetControls(0.0f, 0.0f, 0.0f, 0.65f, true, 0.016f);
    m_targetId = -1;
    ValidateTarget();
    AddMessage("AIRBORNE - WEAPONS READY", 2.0f);
}

glm::vec3 Game::SafeSpawnPoint() const
{
    glm::vec3 spawn(0.0f, 900.0f, 1800.0f);
    spawn.y = std::max(
        spawn.y,
        m_terrain.SurfaceHeightAt(spawn.x, spawn.z) + 500.0f);
    return spawn;
}

void Game::SelectNextTarget()
{
    if (m_enemies.empty())
    {
        m_targetId = -1;
        return;
    }

    int currentIndex = -1;
    for (std::size_t i = 0; i < m_enemies.size(); ++i)
    {
        if (m_enemies[i].Id() == m_targetId && m_enemies[i].IsAlive())
        {
            currentIndex = static_cast<int>(i);
            break;
        }
    }

    for (std::size_t step = 1; step <= m_enemies.size(); ++step)
    {
        const std::size_t index = (static_cast<std::size_t>(currentIndex + 1) + step - 1) % m_enemies.size();
        if (m_enemies[index].IsAlive())
        {
            m_targetId = m_enemies[index].Id();
            return;
        }
    }

    m_targetId = -1;
}

void Game::ValidateTarget()
{
    if (Enemy* target = FindTarget())
    {
        const glm::vec3 toTarget = target->Position() - m_player.flight.position;
        const float distance = glm::length(toTarget);
        (void)distance;
        return;
    }

    m_targetId = -1;

    Enemy* best = nullptr;
    float bestScore = 1.0e30f;
    const glm::vec3 forward = FlightModel::Forward(m_player.flight);

    for (Enemy& enemy : m_enemies)
    {
        if (!enemy.IsAlive())
        {
            continue;
        }

        const glm::vec3 toEnemy = enemy.Position() - m_player.flight.position;
        const float distance = glm::length(toEnemy);
        const glm::vec3 direction = NormalizeOr(toEnemy, forward);
        const float facing = glm::dot(forward, direction);
        float score = distance;
        if (facing < 0.15f)
        {
            score += 2500.0f;
        }
        if (distance > 6000.0f)
        {
            score += 4000.0f;
        }
        if (score < bestScore)
        {
            bestScore = score;
            best = &enemy;
        }
    }

    if (best != nullptr)
    {
        m_targetId = best->Id();
    }
}

Enemy* Game::FindTarget()
{
    for (Enemy& enemy : m_enemies)
    {
        if (enemy.IsAlive() && enemy.Id() == m_targetId)
        {
            return &enemy;
        }
    }
    return nullptr;
}

const Enemy* Game::FindTarget() const
{
    for (const Enemy& enemy : m_enemies)
    {
        if (enemy.IsAlive() && enemy.Id() == m_targetId)
        {
            return &enemy;
        }
    }
    return nullptr;
}

void Game::UpdateCamera(
    float deltaTime,
    int width,
    int height,
    bool lockHeld)
{
    m_cameraRig.Update(
        m_player.flight,
        m_player.alive,
        m_crashPosition,
        FindTarget(),
        lockHeld,
        deltaTime,
        width,
        height,
        m_terrain,
        m_camera);
}

void Game::EmitEngineParticles(
    const glm::mat4& transform,
    const glm::vec3& velocity,
    float throttle,
    float scale,
    float deltaTime)
{
    const glm::mat3 rotation(transform);
    const glm::vec3 backward = NormalizeOr(rotation * glm::vec3(0.0f, 0.0f, 1.0f), glm::vec3(0.0f, 0.0f, 1.0f));
    const float clampedThrottle = std::clamp(throttle, 0.0f, 1.0f);
    const float emissionChance =
        deltaTime * (clampedThrottle > 0.8f ? 40.0f : 26.0f);
    std::uniform_real_distribution<float> chance(0.0f, 1.0f);

    const float engineXs[] = {-0.65f, 0.65f};
    for (float engineX : engineXs)
    {
        if (chance(m_random) > emissionChance)
        {
            continue;
        }

        const glm::vec3 position = transform * glm::vec4(engineX, -0.05f, 6.0f, 1.0f);
        const float jitter = 0.7f * scale;
        const glm::vec3 jitterVector(
            static_cast<float>((m_random() % 200) - 100) * 0.01f * jitter,
            static_cast<float>((m_random() % 200) - 100) * 0.01f * jitter,
            0.0f);
        const glm::vec3 startColor = clampedThrottle > 0.8f
            ? glm::vec3(1.8f, 2.4f, 4.2f)
            : glm::vec3(2.4f, 0.8f, 0.18f);
        m_particles.Spawn(
            position + jitterVector,
            velocity + backward * (6.0f + 20.0f * clampedThrottle) + jitterVector,
            startColor,
            glm::vec3(0.10f, 0.02f, 0.0f),
            0.16f * scale,
            0.04f * scale,
            0.16f + 0.16f * clampedThrottle,
            3.5f,
            0.0f);
    }
}

void Game::EmitPlayerEffects(float deltaTime)
{
    const glm::vec3 forward = FlightModel::Forward(m_player.flight);
    const glm::vec3 up = FlightModel::Up(m_player.flight);
    (void)forward;

    const glm::mat4 transform =
        glm::translate(glm::mat4(1.0f), m_player.flight.position) *
        glm::mat4_cast(m_player.flight.orientation);

    EmitEngineParticles(
        transform,
        m_player.flight.velocity,
        m_player.flight.throttle,
        1.0f,
        deltaTime);

    if (m_player.flight.gForce > 4.0f || m_player.flight.speed > 300.0f)
    {
        const float trailStrength = std::clamp((m_player.flight.gForce - 3.0f) * 0.25f, 0.0f, 1.0f);
        if (m_random() % 100 < static_cast<unsigned>(20 + trailStrength * 70))
        {
            const float wingSign = (m_random() % 2 == 0) ? -1.0f : 1.0f;
            const glm::vec3 wingtip = m_player.flight.position +
                m_player.flight.orientation * glm::vec3(wingSign * 8.0f, 0.0f, 1.0f);
            m_particles.Spawn(
                wingtip,
                m_player.flight.velocity * 0.85f,
                glm::vec3(1.5f, 2.0f, 2.5f),
                glm::vec3(0.1f, 0.15f, 0.2f),
                0.5f,
                0.1f,
                0.9f,
                0.4f,
                0.0f);
        }
    }

    (void)deltaTime;
    (void)up;
}

glm::vec3 Game::LightDirection() const { return kLightDirection; }
glm::vec3 Game::FogColor() const { return kFogColor; }
float Game::FogDensity() const { return kFogDensity; }

void Game::SetupForwardShader()
{
    Shader& shader = m_modelShader;

    shader.Bind();
    shader.SetMat4("uViewProjection", m_camera.ViewProjection());
    shader.SetVec3("uCameraPosition", m_camera.Position());
    shader.SetVec3("uLightDirection", kLightDirection);
    shader.SetVec3("uFogColor", kFogColor);
    shader.SetFloat("uFogDensity", kFogDensity);
}

void Game::RenderShadowCasters(const glm::mat4& lightViewProjection)
{
    Shader& shader = m_shadowShader;
    shader.Bind();
    shader.SetMat4("uViewProjection", lightViewProjection);

    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glDisable(GL_CULL_FACE);

    DrawWorld(shader);
    DrawPlayer(shader);
    DrawOpaqueEnemies(shader);

    glEnable(GL_CULL_FACE);
    Shader::Unbind();
}

void Game::RenderGeometry(int width, int height)
{
    m_hudWidth = width;
    m_hudHeight = height;

    Shader& shader = m_gbufferShader;
    shader.Bind();
    shader.SetMat4("uViewProjection", m_camera.ViewProjection());

    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    glEnable(GL_CULL_FACE);
    glDisable(GL_BLEND);

    DrawWorld(shader);
    DrawPlayer(shader);
    DrawOpaqueEnemies(shader);
    DrawProjectiles(shader);

    Shader::Unbind();
}

void Game::RenderSky()
{
    // 깊이를 쓰지 않으므로, 이후에 그리는 지오메트리/라이팅이 하늘을 덮어쓴다.
    m_skybox.Render(m_camera.Projection(), m_camera.View());
}

void Game::RenderForward(int width, int height)
{
    SetupForwardShader();
    glEnable(GL_DEPTH_TEST);
    DrawTransparentEnemies(m_modelShader);
    m_particles.Render(m_camera.ViewProjection(), m_hudHeight > 0 ? m_hudHeight : height);
    Shader::Unbind();
}

void Game::RenderScene(int width, int height)
{
    m_hudWidth = width;
    m_hudHeight = height;

    RenderSky();

    SetupForwardShader();
    Shader& shader = m_modelShader;

    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    glEnable(GL_CULL_FACE);
    glDisable(GL_BLEND);

    DrawWorld(shader);
    DrawPlayer(shader);
    DrawOpaqueEnemies(shader);
    DrawTransparentEnemies(shader);
    DrawProjectiles(shader);

    m_particles.Render(m_camera.ViewProjection(), m_hudHeight > 0 ? m_hudHeight : height);

    Shader::Unbind();
}

void Game::DrawWorld(Shader& shader)
{
    m_terrain.Draw(shader);
}

void Game::DrawPlayer(Shader& shader)
{
    if (!m_player.alive)
    {
        return;
    }

    const glm::mat4 transform =
        glm::translate(glm::mat4(1.0f), m_player.flight.position) *
        glm::mat4_cast(m_player.flight.orientation);

    shader.SetFloat("uAlpha", 1.0f);
    m_player.visual.Draw(shader, m_unitCube, transform, 1.0f, m_cameraRig.IsCockpit());
}

void Game::DrawOpaqueEnemies(Shader& shader)
{
    for (const Enemy& enemy : m_enemies)
    {
        if (!enemy.IsAlive() || enemy.Alpha() < kOpaqueAlphaThreshold)
        {
            continue;
        }
        enemy.Draw(shader, m_unitCube, false, enemy.Id() == m_targetId);
    }
}

void Game::DrawTransparentEnemies(Shader& shader)
{
    std::vector<const Enemy*> transparent;
    transparent.reserve(m_enemies.size());

    for (const Enemy& enemy : m_enemies)
    {
        if (enemy.IsAlive() && enemy.Alpha() < kOpaqueAlphaThreshold)
        {
            transparent.push_back(&enemy);
        }
    }

    if (transparent.empty())
    {
        return;
    }

    std::sort(
        transparent.begin(),
        transparent.end(),
        [this](const Enemy* a, const Enemy* b)
        {
            return glm::distance(a->Position(), m_camera.Position()) >
                glm::distance(b->Position(), m_camera.Position());
        });

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);

    for (const Enemy* enemy : transparent)
    {
        enemy->Draw(shader, m_unitCube, false, enemy->Id() == m_targetId);
    }

    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

void Game::DrawProjectiles(Shader& shader)
{
    shader.SetBool("uUseLighting", false);
    shader.SetFloat("uSpecularStrength", 0.0f);
    shader.SetFloat("uMetallic", 0.0f);
    shader.SetFloat("uRoughness", 1.0f);
    shader.SetFloat("uAlpha", 1.0f);

    for (const Bullet& bullet : m_bullets)
    {
        const glm::vec3 direction = NormalizeOr(bullet.velocity, glm::vec3(0.0f, 0.0f, -1.0f));
        const glm::mat4 transform =
            glm::translate(glm::mat4(1.0f), bullet.position) *
            glm::mat4_cast(Math::LookRotation(direction, glm::vec3(0.0f, 1.0f, 0.0f))) *
            glm::scale(glm::mat4(1.0f), glm::vec3(0.08f, 0.08f, 1.8f));
        shader.SetMat4("uModel", transform);
        shader.SetMat3("uNormalMatrix", glm::transpose(glm::inverse(glm::mat3(transform))));
        shader.SetVec3("uBaseColor", glm::vec3(0.0f));
        shader.SetVec3("uEmissive", glm::vec3(9.0f, 5.5f, 1.6f));
        m_unitCube.Draw();
    }

    for (const Missile& missile : m_missiles)
    {
        if (!missile.alive)
        {
            continue;
        }

        const glm::vec3 direction = NormalizeOr(missile.velocity, glm::vec3(0.0f, 0.0f, -1.0f));
        const glm::mat4 transform =
            glm::translate(glm::mat4(1.0f), missile.position) *
            glm::mat4_cast(Math::LookRotation(direction, glm::vec3(0.0f, 1.0f, 0.0f))) *
            glm::scale(glm::mat4(1.0f), glm::vec3(0.22f, 0.22f, 1.8f));
        shader.SetMat4("uModel", transform);
        shader.SetMat3("uNormalMatrix", glm::transpose(glm::inverse(glm::mat3(transform))));
        shader.SetVec3("uBaseColor", glm::vec3(0.03f));
        shader.SetVec3("uEmissive", glm::vec3(5.0f, 2.0f, 0.5f));
        m_unitCube.Draw();
    }
}

bool Game::WorldToScreen(
    const glm::vec3& worldPosition,
    glm::vec2& screenPosition,
    float& depth) const
{
    const glm::vec4 clip = m_camera.ViewProjection() * glm::vec4(worldPosition, 1.0f);
    if (clip.w <= 0.001f)
    {
        return false;
    }

    const glm::vec3 ndc = glm::vec3(clip) / clip.w;
    if (ndc.z < -1.0f || ndc.z > 1.0f)
    {
        return false;
    }

    screenPosition = glm::vec2(
        (ndc.x * 0.5f + 0.5f) * static_cast<float>(m_hudWidth),
        (1.0f - (ndc.y * 0.5f + 0.5f)) * static_cast<float>(m_hudHeight));
    depth = ndc.z;
    return true;
}

void Game::RenderHud(int width, int height, bool paused)
{
    m_hudWidth = width;
    m_hudHeight = height;

    const float s = std::clamp(static_cast<float>(height) / 720.0f, 0.8f, 2.0f);
    const glm::vec4 cyan(0.30f, 0.94f, 1.0f, 0.92f);
    const glm::vec4 dim(0.18f, 0.52f, 0.62f, 0.75f);
    const glm::vec4 white(0.88f, 0.93f, 0.98f, 0.92f);
    const glm::vec4 red(1.0f, 0.28f, 0.22f, 0.95f);
    const glm::vec4 amber(1.0f, 0.72f, 0.20f, 0.95f);

    m_hud.Begin(width, height);

    const float margin = 24.0f * s;
    char buffer[192];

    m_hud.Text(margin, margin, "SCORE", 1.35f * s, dim);
    std::snprintf(buffer, sizeof(buffer), "%06d", m_score);
    m_hud.Text(margin, margin + 14.0f * s, buffer, 2.6f * s, cyan);

    std::snprintf(buffer, sizeof(buffer), "KILLS %02d", m_kills);
    m_hud.Text(margin, margin + 42.0f * s, buffer, 1.4f * s, dim);
    std::snprintf(buffer, sizeof(buffer), "HOSTILES %02d", static_cast<int>(m_enemies.size()));
    m_hud.Text(margin, margin + 54.0f * s, buffer, 1.4f * s, dim);

    const float bottomLeftY = height - 124.0f * s;
    m_hud.Text(margin, bottomLeftY, "SPD", 1.4f * s, dim);
    std::snprintf(buffer, sizeof(buffer), "%03d KM/H", static_cast<int>(m_player.flight.speed * 3.6f));
    m_hud.Text(margin + 34.0f * s, bottomLeftY - 4.0f * s, buffer, 2.3f * s, white);

    m_hud.Text(margin, bottomLeftY + 24.0f * s, "ALT", 1.4f * s, dim);
    std::snprintf(buffer, sizeof(buffer), "%04d M", static_cast<int>(m_player.flight.position.y));
    m_hud.Text(margin + 34.0f * s, bottomLeftY + 20.0f * s, buffer, 2.3f * s, white);

    m_hud.Text(margin, bottomLeftY + 48.0f * s, "THR", 1.4f * s, dim);
    m_hud.Rect(margin + 34.0f * s, bottomLeftY + 51.0f * s, 150.0f * s, 6.0f * s,
        glm::vec4(0.04f, 0.10f, 0.13f, 0.8f));
    m_hud.Rect(margin + 34.0f * s, bottomLeftY + 51.0f * s,
        150.0f * s * m_player.flight.throttle, 6.0f * s, cyan);
    std::snprintf(buffer, sizeof(buffer), "%03d%%", static_cast<int>(m_player.flight.throttle * 100.0f));
    m_hud.Text(margin + 190.0f * s, bottomLeftY + 48.0f * s, buffer, 1.4f * s, dim);

    const float centerX = static_cast<float>(width) * 0.5f;
    const float centerY = static_cast<float>(height) * 0.5f;
    const float crosshair = 12.0f * s;
    m_hud.Circle(centerX, centerY, crosshair, 28, 1.4f * s, cyan);
    m_hud.Line(centerX - 22.0f * s, centerY, centerX - 8.0f * s, centerY, 1.3f * s, cyan);
    m_hud.Line(centerX + 8.0f * s, centerY, centerX + 22.0f * s, centerY, 1.3f * s, cyan);
    m_hud.Line(centerX, centerY - 22.0f * s, centerX, centerY - 8.0f * s, 1.3f * s, cyan);
    m_hud.Line(centerX, centerY + 8.0f * s, centerX, centerY + 22.0f * s, 1.3f * s, cyan);

    DrawTargetBoxes(glm::vec2(centerX, centerY), s);
    DrawTargetInfo(s);
    DrawRadar(s);
    DrawWarnings(s);

    const float rightX = static_cast<float>(width) - margin;
    const glm::vec4 gearColor = m_player.gearDown ? amber : dim;
    const auto rightAligned = [&](float y, const std::string& text, float pixelSize, const glm::vec4& color)
    {
        m_hud.Text(rightX - m_hud.TextWidth(text, pixelSize), y, text, pixelSize, color);
    };

    rightAligned(height - 130.0f * s, m_player.gearDown ? "GEAR DOWN" : "GEAR UP", 1.3f * s, gearColor);
    rightAligned(height - 116.0f * s, m_cameraRig.IsCockpit() ? "CAM COCKPIT" : "CAM CHASE", 1.3f * s, dim);
    rightAligned(height - 102.0f * s, m_helpVisible ? "H HELP ON" : "H HELP", 1.3f * s, dim);
    rightAligned(height - 70.0f * s, m_player.gunCooldown > 0.0f ? "GUN WAIT" : "GUN READY",
        1.4f * s, m_player.gunCooldown > 0.0f ? dim : white);
    std::snprintf(buffer, sizeof(buffer), "MSL %02d", m_player.missileAmmo);
    rightAligned(height - 54.0f * s, buffer, 1.4f * s, m_player.missileAmmo > 0 ? white : red);

    if (m_messageTimer > 0.0f && !m_message.empty())
    {
        const float alpha = std::clamp(m_messageTimer, 0.0f, 1.0f);
        const glm::vec4 messageColor(0.95f, 0.92f, 0.60f, alpha);
        const float messageWidth = m_hud.TextWidth(m_message, 1.7f * s);
        m_hud.Text(centerX - messageWidth * 0.5f, 110.0f * s, m_message, 1.7f * s, messageColor);
    }

    if (!paused && !m_helpVisible)
    {
        const char* hint = "H CONTROLS   TAB/T TARGET";
        const float hintWidth = m_hud.TextWidth(hint, 1.2f * s);
        m_hud.Text(centerX - hintWidth * 0.5f, height - 24.0f * s, hint, 1.2f * s, dim);
    }

    if (m_helpVisible && !paused)
    {
        DrawHelpOverlay(s);
    }

    if (paused)
    {
        DrawPauseOverlay(paused, s);
    }

    m_hud.End();
}

void Game::DrawTargetBoxes(const glm::vec2& screenCenter, float uiScale)
{
    (void)screenCenter;

    const glm::vec4 dimBox(0.30f, 0.72f, 0.80f, 0.55f);
    const glm::vec4 selectedBox(1.0f, 0.72f, 0.20f, 0.95f);

    for (const Enemy& enemy : m_enemies)
    {
        if (!enemy.IsAlive())
        {
            continue;
        }

        glm::vec2 screen;
        float depth = 0.0f;
        if (!WorldToScreen(enemy.Position(), screen, depth))
        {
            continue;
        }

        if (screen.x < -80.0f || screen.y < -80.0f ||
            screen.x > static_cast<float>(m_hudWidth) + 80.0f ||
            screen.y > static_cast<float>(m_hudHeight) + 80.0f)
        {
            continue;
        }

        const bool selected = enemy.Id() == m_targetId;
        const float distance = glm::distance(enemy.Position(), m_camera.Position());
        const float boxSize = std::clamp(
            2400.0f / std::max(distance, 200.0f),
            7.0f,
            28.0f) * uiScale * std::clamp(enemy.DisplayScale(), 0.6f, 3.0f);

        const glm::vec4 color = selected ? selectedBox : dimBox;
        const float thickness = (selected ? 2.0f : 1.2f) * uiScale;
        const float left = screen.x - boxSize;
        const float right = screen.x + boxSize;
        const float top = screen.y - boxSize;
        const float bottom = screen.y + boxSize;
        const float corner = boxSize * 0.35f;

        m_hud.Line(left, top, left + corner, top, thickness, color);
        m_hud.Line(left, top, left, top + corner, thickness, color);
        m_hud.Line(right, top, right - corner, top, thickness, color);
        m_hud.Line(right, top, right, top + corner, thickness, color);
        m_hud.Line(left, bottom, left + corner, bottom, thickness, color);
        m_hud.Line(left, bottom, left, bottom - corner, thickness, color);
        m_hud.Line(right, bottom, right - corner, bottom, thickness, color);
        m_hud.Line(right, bottom, right, bottom - corner, thickness, color);

        if (selected)
        {
            m_hud.Line(screen.x - 4.0f * uiScale, screen.y, screen.x + 4.0f * uiScale, screen.y, thickness, color);
            m_hud.Line(screen.x, screen.y - 4.0f * uiScale, screen.x, screen.y + 4.0f * uiScale, thickness, color);
        }
    }
}

void Game::DrawTargetInfo(float uiScale)
{
    const Enemy* target = FindTarget();
    const float margin = 24.0f * uiScale;
    const float x = static_cast<float>(m_hudWidth) - margin;
    const glm::vec4 dim(0.40f, 0.65f, 0.70f, 0.85f);
    const glm::vec4 white(0.92f, 0.94f, 0.95f, 0.92f);
    const glm::vec4 amber(1.0f, 0.72f, 0.20f, 0.95f);
    char buffer[192];

    if (target == nullptr)
    {
        const char* text = "NO TARGET";
        m_hud.Text(x - m_hud.TextWidth(text, 1.7f * uiScale), margin, text, 1.7f * uiScale, dim);
        return;
    }

    std::snprintf(buffer, sizeof(buffer), "TGT %02d  %s", target->Id(),
        target->IsAdvanced() ? "AI ADV" : "AI BASIC");
    m_hud.Text(x - m_hud.TextWidth(buffer, 1.6f * uiScale), margin, buffer, 1.6f * uiScale, amber);

    std::snprintf(buffer, sizeof(buffer), "STATE %s", target->StateLabel());
    m_hud.Text(x - m_hud.TextWidth(buffer, 1.3f * uiScale), margin + 16.0f * uiScale, buffer, 1.3f * uiScale, dim);

    const float distance = glm::distance(target->Position(), m_player.flight.position);
    std::snprintf(buffer, sizeof(buffer), "DIST  %04d M", static_cast<int>(distance));
    m_hud.Text(x - m_hud.TextWidth(buffer, 1.3f * uiScale), margin + 32.0f * uiScale, buffer, 1.3f * uiScale, white);

    std::snprintf(buffer, sizeof(buffer), "ALPHA %.2f%s", target->Alpha(),
        target->IsStealth() ? " STEALTH" : "");
    m_hud.Text(x - m_hud.TextWidth(buffer, 1.3f * uiScale), margin + 48.0f * uiScale, buffer, 1.3f * uiScale,
        target->IsStealth() ? amber : white);

    std::snprintf(buffer, sizeof(buffer), "SCALE %.2f", target->DisplayScale());
    m_hud.Text(x - m_hud.TextWidth(buffer, 1.3f * uiScale), margin + 64.0f * uiScale, buffer, 1.3f * uiScale, white);

    std::snprintf(buffer, sizeof(buffer), "HP %03d", static_cast<int>(target->Health()));
    m_hud.Text(x - m_hud.TextWidth(buffer, 1.3f * uiScale), margin + 80.0f * uiScale, buffer, 1.3f * uiScale, dim);

    const glm::vec3 forward = FlightModel::Forward(m_player.flight);
    const glm::vec3 direction = NormalizeOr(target->Position() - m_player.flight.position, forward);
    if (glm::dot(forward, direction) > 0.45f && distance < 4500.0f)
    {
        const float width = m_hud.TextWidth("LOCK", 1.5f * uiScale);
        m_hud.Text(
            static_cast<float>(m_hudWidth) * 0.5f - width * 0.5f,
            95.0f * uiScale,
            "LOCK",
            1.5f * uiScale,
            amber);
    }
}

void Game::DrawRadar(float uiScale)
{
    const float radius = 70.0f * uiScale;
    const float centerX = static_cast<float>(m_hudWidth) * 0.5f;
    const float centerY = static_cast<float>(m_hudHeight) - 86.0f * uiScale;
    const glm::vec4 dim(0.20f, 0.55f, 0.62f, 0.7f);
    const glm::vec4 red(1.0f, 0.30f, 0.24f, 0.9f);
    const glm::vec4 amber(1.0f, 0.72f, 0.20f, 1.0f);

    m_hud.Circle(centerX, centerY, radius, 48, 1.2f * uiScale, dim);
    m_hud.Line(centerX - radius, centerY, centerX + radius, centerY, 1.0f * uiScale, dim);
    m_hud.Line(centerX, centerY - radius, centerX, centerY + radius, 1.0f * uiScale, dim);
    m_hud.Rect(centerX - 2.5f * uiScale, centerY - 2.5f * uiScale,
        5.0f * uiScale, 5.0f * uiScale, dim);

    const glm::vec3 forward = FlatForward(FlightModel::Forward(m_player.flight));
    const glm::vec3 right = NormalizeOr(
        glm::cross(forward, glm::vec3(0.0f, 1.0f, 0.0f)),
        glm::vec3(1.0f, 0.0f, 0.0f));
    const float radarRange = 6000.0f;

    for (const Enemy& enemy : m_enemies)
    {
        if (!enemy.IsAlive())
        {
            continue;
        }

        const glm::vec3 relative = enemy.Position() - m_player.flight.position;
        float x = glm::dot(relative, right) / radarRange * radius;
        float y = glm::dot(relative, forward) / radarRange * radius;
        const float length = glm::length(glm::vec2(x, y));
        if (length > radius)
        {
            x *= radius / length;
            y *= radius / length;
        }

        const bool selected = enemy.Id() == m_targetId;
        const glm::vec4 color = selected ? amber : red;
        const float size = (selected ? 3.5f : 2.4f) * uiScale;
        m_hud.Rect(centerX + x - size, centerY - y - size, size * 2.0f, size * 2.0f, color);
    }

    const char* label = "RADAR";
    m_hud.Text(centerX - m_hud.TextWidth(label, 1.1f * uiScale) * 0.5f,
        centerY + radius + 8.0f * uiScale, label, 1.1f * uiScale, dim);
}

void Game::DrawWarnings(float uiScale)
{
    const float centerX = static_cast<float>(m_hudWidth) * 0.5f;
    const float centerY = static_cast<float>(m_hudHeight) * 0.5f;
    const glm::vec4 red(1.0f, 0.25f, 0.20f, 0.95f);
    const glm::vec4 amber(1.0f, 0.72f, 0.20f, 0.95f);

    const bool blink = std::fmod(m_elapsedTime, 0.7f) < 0.4f;

    if (!m_player.alive)
    {
        const char* crashed = "AIRCRAFT LOST";
        m_hud.Text(centerX - m_hud.TextWidth(crashed, 3.4f * uiScale) * 0.5f,
            centerY - 20.0f * uiScale, crashed, 3.4f * uiScale, red);
        char buffer[96];
        std::snprintf(buffer, sizeof(buffer), "RESPAWN IN %.1f", std::max(m_player.respawnTimer, 0.0f));
        m_hud.Text(centerX - m_hud.TextWidth(buffer, 1.8f * uiScale) * 0.5f,
            centerY + 20.0f * uiScale, buffer, 1.8f * uiScale, amber);
        return;
    }

    if (m_player.flight.stalled && blink)
    {
        const char* text = "STALL";
        m_hud.Text(centerX - m_hud.TextWidth(text, 2.2f * uiScale) * 0.5f,
            centerY + 34.0f * uiScale, text, 2.2f * uiScale, red);
    }

    const float ground = m_terrain.SurfaceHeightAt(
        m_player.flight.position.x,
        m_player.flight.position.z);
    if (m_player.flight.position.y - ground < 170.0f && blink)
    {
        const char* text = "PULL UP";
        m_hud.Text(centerX - m_hud.TextWidth(text, 2.2f * uiScale) * 0.5f,
            centerY + 52.0f * uiScale, text, 2.2f * uiScale, red);
    }

    if (m_player.missileAmmo <= 0)
    {
        const char* text = "MISSILES EMPTY";
        m_hud.Text(centerX - m_hud.TextWidth(text, 1.2f * uiScale) * 0.5f,
            centerY + 70.0f * uiScale, text, 1.2f * uiScale, amber);
    }
}

void Game::DrawHelpOverlay(float uiScale)
{
    const float width = 510.0f * uiScale;
    const float height = 330.0f * uiScale;
    const float x = static_cast<float>(m_hudWidth) * 0.5f - width * 0.5f;
    const float y = 90.0f * uiScale;

    m_hud.Rect(x, y, width, height, glm::vec4(0.005f, 0.025f, 0.04f, 0.82f));
    m_hud.Line(x, y, x + width, y, 1.5f * uiScale, glm::vec4(0.2f, 0.8f, 0.9f, 0.9f));

    const float textX = x + 22.0f * uiScale;
    float textY = y + 18.0f * uiScale;
    const float lineHeight = 24.0f * uiScale;
    const float pixel = 1.5f * uiScale;
    const glm::vec4 dim(0.45f, 0.72f, 0.78f, 0.9f);
    const glm::vec4 white(0.90f, 0.95f, 0.98f, 0.95f);

    m_hud.Text(textX, textY, "CONTROLS", 2.0f * uiScale, white);
    textY += lineHeight + 8.0f * uiScale;

    const char* lines[] = {
        "W/S        PITCH DOWN/UP",
        "A/D        ROLL LEFT/RIGHT",
        "Q/E        YAW LEFT/RIGHT",
        "SHIFT/CTRL THROTTLE UP/DOWN",
        "MOUSE      PITCH / ROLL",
        "LMB/F      MACHINE GUN",
        "SPACE/RMB  GUIDED MISSILE",
        "TAB/T      NEXT TARGET",
        "C          COCKPIT / CHASE",
        "G          LANDING GEAR",
        "R          RESTART SORTIE",
        "ESC        PAUSE",
        "1/2        Enemy alpha down/up",
        "3/4        Enemy scale down/up",
    };

    for (const char* line : lines)
    {
        m_hud.Text(textX, textY, line, pixel, dim);
        textY += lineHeight;
    }
}

void Game::DrawPauseOverlay(bool paused, float uiScale)
{
    if (!paused)
    {
        return;
    }

    m_hud.Rect(
        0.0f,
        0.0f,
        static_cast<float>(m_hudWidth),
        static_cast<float>(m_hudHeight),
        glm::vec4(0.005f, 0.015f, 0.025f, 0.68f));

    const float centerX = static_cast<float>(m_hudWidth) * 0.5f;
    const char* title = "PAUSED";
    m_hud.Text(centerX - m_hud.TextWidth(title, 4.0f * uiScale) * 0.5f,
        160.0f * uiScale, title, 4.0f * uiScale, glm::vec4(0.4f, 0.95f, 1.0f, 1.0f));

    const char* line1 = "ESC OR CLICK TO RESUME";
    m_hud.Text(centerX - m_hud.TextWidth(line1, 1.7f * uiScale) * 0.5f,
        205.0f * uiScale, line1, 1.7f * uiScale, glm::vec4(0.9f, 0.95f, 1.0f, 0.95f));

    const char* line2 = "W/S PITCH   A/D ROLL   Q/E YAW";
    m_hud.Text(centerX - m_hud.TextWidth(line2, 1.4f * uiScale) * 0.5f,
        245.0f * uiScale, line2, 1.4f * uiScale, glm::vec4(0.5f, 0.75f, 0.8f, 0.95f));

    const char* line3 = "LMB/F GUN   SPACE/RMB MISSILE   TAB/T TARGET";
    m_hud.Text(centerX - m_hud.TextWidth(line3, 1.4f * uiScale) * 0.5f,
        265.0f * uiScale, line3, 1.4f * uiScale, glm::vec4(0.5f, 0.75f, 0.8f, 0.95f));

    const char* line4 = "C CAMERA   G GEAR   H HELP   R RESTART";
    m_hud.Text(centerX - m_hud.TextWidth(line4, 1.4f * uiScale) * 0.5f,
        285.0f * uiScale, line4, 1.4f * uiScale, glm::vec4(0.5f, 0.75f, 0.8f, 0.95f));
}

void Game::AddMessage(const std::string& message, float duration)
{
    m_message = message;
    m_messageTimer = duration;
}
