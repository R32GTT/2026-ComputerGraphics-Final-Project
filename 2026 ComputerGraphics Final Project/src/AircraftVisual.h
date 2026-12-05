#pragma once

#include "Mesh.h"
#include "Model.h"
#include "Shader.h"

#include <glm/glm.hpp>

#include <memory>
#include <string>
#include <vector>

enum class SurfaceKind
{
    Static,
    AileronLeft,
    AileronRight,
    Elevator,
    Rudder,
    Gear,
    EngineGlow,
    Cockpit
};

struct AircraftPart
{
    std::string name;
    glm::vec3 pivot{0.0f};
    glm::vec3 offset{0.0f};
    glm::vec3 scale{1.0f};
    glm::vec3 color{0.5f};
    glm::vec3 emissive{0.0f};
    glm::vec3 hingeAxis{1.0f, 0.0f, 0.0f};
    float hingeAngle = 0.0f;
    float maxHingeAngle = 0.35f;
    float controlSign = 1.0f;
    float metallic = 0.0f;
    float roughness = 0.5f;
    bool hideInCockpit = true;
    bool cockpitOnly = false;
    bool unlit = false;
    SurfaceKind surface = SurfaceKind::Static;

    // Populated by SetControls().
    float currentAngle = 0.0f;
    float engineIntensity = 1.0f;
};

class AircraftVisual
{
public:
    void ConfigurePlayer();
    void ConfigureEnemy();

    void SetModel(std::shared_ptr<const Model> model);
    bool HasModel() const { return m_modelInstance != nullptr; }

    void SetControls(
        float pitchCommand,
        float rollCommand,
        float yawCommand,
        float throttle,
        bool gearDown,
        float deltaTime);

    void Draw(
        Shader& shader,
        const Mesh& unitCube,
        const glm::mat4& aircraftTransform,
        float alpha,
        bool cockpitView) const;

private:
    void AddPart(
        const std::string& name,
        const glm::vec3& pivot,
        const glm::vec3& center,
        const glm::vec3& scale,
        const glm::vec3& color,
        const glm::vec3& emissive,
        SurfaceKind surface,
        float controlSign,
        bool hideInCockpit,
        bool cockpitOnly,
        bool unlit = false,
        const glm::vec3& hingeAxis = glm::vec3(1.0f, 0.0f, 0.0f));

    void BuildParts(
        const glm::vec3& primary,
        const glm::vec3& secondary,
        const glm::vec3& accent,
        const glm::vec3& engineColor);

    std::vector<AircraftPart> m_parts;
    std::shared_ptr<const Model> m_model;
    std::unique_ptr<ModelInstance> m_modelInstance;
    glm::mat4 m_modelTransform{1.0f};
    glm::vec3 m_modelTint{1.0f};
    float m_gearPosition = 1.0f;
    float m_rollControl = 0.0f;
    float m_pitchControl = 0.0f;
    float m_yawControl = 0.0f;
    float m_throttle = 0.0f;
};
