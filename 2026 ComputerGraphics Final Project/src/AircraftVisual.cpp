#include "AircraftVisual.h"

#include "MathUtils.h"

#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <utility>

void AircraftVisual::ConfigurePlayer()
{
    BuildParts(
        glm::vec3(0.30f, 0.36f, 0.42f),
        glm::vec3(0.50f, 0.56f, 0.63f),
        glm::vec3(0.10f, 0.16f, 0.20f),
        glm::vec3(4.0f, 1.6f, 0.7f));
}

void AircraftVisual::ConfigureEnemy()
{
    BuildParts(
        glm::vec3(0.32f, 0.075f, 0.065f),
        glm::vec3(0.55f, 0.15f, 0.10f),
        glm::vec3(0.12f, 0.04f, 0.035f),
        glm::vec3(5.0f, 1.5f, 0.45f));
}

void AircraftVisual::SetModel(std::shared_ptr<const Model> model)
{
    m_model = std::move(model);
    m_modelInstance.reset();

    if (!m_model)
    {
        m_modelTransform = glm::mat4(1.0f);
        return;
    }

    m_modelInstance = std::make_unique<ModelInstance>(m_model);

    const ModelBounds& bounds = m_model->Bounds();
    const glm::vec3 center = (bounds.min + bounds.max) * 0.5f;
    const float length = std::max(bounds.max.z - bounds.min.z, 0.001f);
    const float scale = 14.0f / length;

    m_modelTransform =
        glm::scale(glm::mat4(1.0f), glm::vec3(scale)) *
        glm::translate(glm::mat4(1.0f), -center);
}

void AircraftVisual::BuildParts(
    const glm::vec3& primary,
    const glm::vec3& secondary,
    const glm::vec3& accent,
    const glm::vec3& engineColor)
{
    m_parts.clear();

    const glm::vec3 noEmissive(0.0f);

    // Fuselage and nose.
    AddPart("body", glm::vec3(0.0f), {0.0f, 0.0f, 0.0f}, {1.7f, 1.0f, 10.5f},
        primary, noEmissive, SurfaceKind::Static, 1.0f, true, false);
    AddPart("nose", glm::vec3(0.0f), {0.0f, 0.0f, -6.4f}, {0.7f, 0.5f, 2.5f},
        secondary, noEmissive, SurfaceKind::Static, 1.0f, true, false);
    AddPart("spine", glm::vec3(0.0f), {0.0f, 0.55f, 1.5f}, {0.55f, 0.4f, 5.0f},
        accent, noEmissive, SurfaceKind::Static, 1.0f, true, false);

    // Canopy (external).
    AddPart("canopy", glm::vec3(0.0f), {0.0f, 0.8f, -2.4f}, {0.85f, 0.5f, 2.1f},
        glm::vec3(0.025f, 0.12f, 0.15f), glm::vec3(0.02f, 0.06f, 0.08f),
        SurfaceKind::Static, 1.0f, true, false);

    // Wings.
    AddPart("wing_L", glm::vec3(0.0f), {-4.4f, 0.0f, 1.0f}, {7.6f, 0.16f, 3.5f},
        secondary, noEmissive, SurfaceKind::Static, 1.0f, true, false);
    AddPart("wing_R", glm::vec3(0.0f), {4.4f, 0.0f, 1.0f}, {7.6f, 0.16f, 3.5f},
        secondary, noEmissive, SurfaceKind::Static, 1.0f, true, false);

    // Ailerons: hinge at the trailing edge. Left and right deflect opposite ways.
    AddPart("aileron_L", {-5.5f, 0.0f, 2.6f}, {-5.5f, 0.0f, 3.25f}, {2.2f, 0.11f, 1.0f},
        accent, noEmissive, SurfaceKind::AileronLeft, 1.0f, true, false);
    AddPart("aileron_R", {5.5f, 0.0f, 2.6f}, {5.5f, 0.0f, 3.25f}, {2.2f, 0.11f, 1.0f},
        accent, noEmissive, SurfaceKind::AileronRight, -1.0f, true, false);

    // Horizontal tail and elevators.
    AddPart("tail_L", glm::vec3(0.0f), {-2.3f, 0.15f, 4.9f}, {3.5f, 0.14f, 2.1f},
        secondary, noEmissive, SurfaceKind::Static, 1.0f, true, false);
    AddPart("tail_R", glm::vec3(0.0f), {2.3f, 0.15f, 4.9f}, {3.5f, 0.14f, 2.1f},
        secondary, noEmissive, SurfaceKind::Static, 1.0f, true, false);
    AddPart("elevator_L", {-2.3f, 0.15f, 5.85f}, {-2.3f, 0.15f, 6.25f}, {2.1f, 0.12f, 0.9f},
        accent, noEmissive, SurfaceKind::Elevator, -1.0f, true, false);
    AddPart("elevator_R", {2.3f, 0.15f, 5.85f}, {2.3f, 0.15f, 6.25f}, {2.1f, 0.12f, 0.9f},
        accent, noEmissive, SurfaceKind::Elevator, -1.0f, true, false);

    // Vertical fin and rudder.
    AddPart("fin", glm::vec3(0.0f), {0.0f, 1.6f, 4.9f}, {0.18f, 2.3f, 2.4f},
        secondary, noEmissive, SurfaceKind::Static, 1.0f, true, false);
    AddPart("rudder", {0.0f, 1.6f, 6.0f}, {0.0f, 1.6f, 6.45f}, {0.18f, 2.0f, 0.9f},
        accent, noEmissive, SurfaceKind::Rudder, 1.0f, true, false,
        false, glm::vec3(0.0f, 1.0f, 0.0f));

    // Engine nacelles and emissive exhausts.
    AddPart("engine_L", glm::vec3(0.0f), {-0.65f, -0.05f, 5.3f}, {0.7f, 0.7f, 1.2f},
        accent, noEmissive, SurfaceKind::Static, 1.0f, true, false);
    AddPart("engine_R", glm::vec3(0.0f), {0.65f, -0.05f, 5.3f}, {0.7f, 0.7f, 1.2f},
        accent, noEmissive, SurfaceKind::Static, 1.0f, true, false);
    AddPart("exhaust_L", glm::vec3(0.0f), {-0.65f, -0.05f, 5.95f}, {0.42f, 0.42f, 0.12f},
        engineColor, engineColor, SurfaceKind::EngineGlow, 1.0f, true, false,
        true);
    AddPart("exhaust_R", glm::vec3(0.0f), {0.65f, -0.05f, 5.95f}, {0.42f, 0.42f, 0.12f},
        engineColor, engineColor, SurfaceKind::EngineGlow, 1.0f, true, false,
        true);

    // Landing gear. These retract by rotating around a hinge near the fuselage.
    AddPart("gear_front", {0.0f, -0.45f, -2.8f}, {0.0f, -1.3f, -2.8f}, {0.18f, 1.7f, 0.18f},
        accent, noEmissive, SurfaceKind::Gear, 1.0f, true, false);
    AddPart("gear_front_wheel", {0.0f, -0.45f, -2.8f}, {0.0f, -2.15f, -2.8f},
        {0.55f, 0.34f, 0.55f}, glm::vec3(0.025f), noEmissive,
        SurfaceKind::Gear, 1.0f, true, false);
    AddPart("gear_L", {-1.0f, -0.45f, 0.8f}, {-1.0f, -1.1f, 0.8f}, {0.18f, 1.5f, 0.18f},
        accent, noEmissive, SurfaceKind::Gear, 1.0f, true, false);
    AddPart("gear_L_wheel", {-1.0f, -0.45f, 0.8f}, {-1.0f, -1.9f, 0.8f},
        {0.62f, 0.36f, 0.62f}, glm::vec3(0.025f), noEmissive,
        SurfaceKind::Gear, 1.0f, true, false);
    AddPart("gear_R", {1.0f, -0.45f, 0.8f}, {1.0f, -1.1f, 0.8f}, {0.18f, 1.5f, 0.18f},
        accent, noEmissive, SurfaceKind::Gear, 1.0f, true, false);
    AddPart("gear_R_wheel", {1.0f, -0.45f, 0.8f}, {1.0f, -1.9f, 0.8f},
        {0.62f, 0.36f, 0.62f}, glm::vec3(0.025f), noEmissive,
        SurfaceKind::Gear, 1.0f, true, false);

    // Cockpit-only interior. The first-person camera sits just behind this.
    AddPart("cockpit_dash", glm::vec3(0.0f), {0.0f, 0.50f, -3.15f}, {1.25f, 0.42f, 0.35f},
        glm::vec3(0.035f, 0.045f, 0.05f), noEmissive,
        SurfaceKind::Cockpit, 1.0f, false, true);
    AddPart("cockpit_screen", glm::vec3(0.0f), {0.0f, 0.72f, -3.32f}, {0.62f, 0.20f, 0.03f},
        glm::vec3(0.02f), glm::vec3(0.15f, 0.55f, 0.65f),
        SurfaceKind::Cockpit, 1.0f, false, true, true);
    AddPart("cockpit_stick", glm::vec3(0.0f), {0.0f, 0.30f, -2.35f}, {0.07f, 0.55f, 0.07f},
        glm::vec3(0.02f), noEmissive,
        SurfaceKind::Cockpit, 1.0f, false, true);
    AddPart("canopy_frame_L", glm::vec3(0.0f), {-0.80f, 1.00f, -3.10f}, {0.06f, 0.06f, 1.8f},
        accent, noEmissive,
        SurfaceKind::Cockpit, 1.0f, false, true);
    AddPart("canopy_frame_R", glm::vec3(0.0f), {0.80f, 1.00f, -3.10f}, {0.06f, 0.06f, 1.8f},
        accent, noEmissive,
        SurfaceKind::Cockpit, 1.0f, false, true);

        for (AircraftPart& part : m_parts)
    {
        const std::string& n = part.name;
        if (n == "canopy")
        {
            part.metallic = 0.0f;  part.roughness = 0.05f;
        }
        else if (n.rfind("engine_", 0) == 0 || n.rfind("exhaust_", 0) == 0)
        {
            part.metallic = 1.0f;  part.roughness = 0.35f;
        }
        else if (n.rfind("gear_", 0) == 0)
        {
            part.metallic = 0.8f;  part.roughness = 0.5f;
        }
    }
}

void AircraftVisual::SetControls(
    float pitchCommand,
    float rollCommand,
    float yawCommand,
    float throttle,
    bool gearDown,
    float deltaTime)
{
    m_pitchControl = std::clamp(pitchCommand, -1.0f, 1.0f);
    m_rollControl = std::clamp(rollCommand, -1.0f, 1.0f);
    m_yawControl = std::clamp(yawCommand, -1.0f, 1.0f);
    m_throttle = std::clamp(throttle, 0.0f, 1.0f);

    const float gearTarget = gearDown ? 1.0f : 0.0f;
    m_gearPosition = Math::Damp(m_gearPosition, gearTarget, 2.5f, deltaTime);

    for (AircraftPart& part : m_parts)
    {
        switch (part.surface)
        {
        case SurfaceKind::AileronLeft:
        case SurfaceKind::AileronRight:
            part.currentAngle = part.controlSign * m_rollControl * part.maxHingeAngle;
            break;
        case SurfaceKind::Elevator:
            part.currentAngle = part.controlSign * m_pitchControl * part.maxHingeAngle;
            break;
        case SurfaceKind::Rudder:
            part.currentAngle = part.controlSign * m_yawControl * part.maxHingeAngle;
            break;
        case SurfaceKind::Gear:
            part.currentAngle = (1.0f - m_gearPosition) * 1.45f;
            break;
        case SurfaceKind::EngineGlow:
            part.engineIntensity = 0.3f + m_throttle * 2.2f;
            break;
        default:
            break;
        }
    }
}

void AircraftVisual::Draw(
    Shader& shader,
    const Mesh& unitCube,
    const glm::mat4& aircraftTransform,
    float alpha,
    bool cockpitView) const
{
    const float clampedAlpha = std::clamp(alpha, 0.0f, 1.0f);

    shader.SetBool("uHasAlbedo", false);

    if (m_modelInstance && !cockpitView)
    {
        shader.SetFloat("uSpecularStrength", 0.38f);
        // ModelInstance::Draw는 PBR 값을 설정하지 않으므로 기체 도장 값으로 지정
        shader.SetFloat("uMetallic", 0.3f);
        shader.SetFloat("uRoughness", 0.45f);
        m_modelInstance->Draw(
            shader,
            aircraftTransform * m_modelTransform,
            clampedAlpha,
            m_modelTint);
        shader.SetBool("uHasAlbedo", false);
        return;
    }

    shader.SetFloat("uSpecularStrength", 0.38f);

    for (const AircraftPart& part : m_parts)
    {
        if (cockpitView)
        {
            if (!part.cockpitOnly)
            {
                continue;
            }
        }
        else if (part.cockpitOnly)
        {
            continue;
        }

        const glm::mat4 hinge = glm::translate(glm::mat4(1.0f), part.pivot);
        const glm::mat4 rotation = glm::rotate(
            glm::mat4(1.0f),
            part.currentAngle,
            part.hingeAxis);
        const glm::mat4 offset = glm::translate(glm::mat4(1.0f), part.offset);
        const glm::mat4 scale = glm::scale(glm::mat4(1.0f), part.scale);

        const glm::mat4 model =
            aircraftTransform * hinge * rotation * offset * scale;

        shader.SetMat4("uModel", model);
        shader.SetMat3("uNormalMatrix", glm::transpose(glm::inverse(glm::mat3(model))));
        shader.SetVec3("uBaseColor", part.color);
        shader.SetFloat("uMetallic", part.metallic);
        shader.SetFloat("uRoughness", part.roughness);
        shader.SetVec3(
            "uEmissive",
            part.emissive * (part.surface == SurfaceKind::EngineGlow ? part.engineIntensity : 1.0f));
        shader.SetFloat("uAlpha", clampedAlpha);
        shader.SetBool("uUseLighting", !part.unlit);
        unitCube.Draw();
    }
}

void AircraftVisual::AddPart(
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
    bool unlit,
    const glm::vec3& hingeAxis)
{
    AircraftPart part;
    part.name = name;
    part.pivot = pivot;
    part.offset = center - pivot;
    part.scale = scale;
    part.color = color;
    part.emissive = emissive;
    part.hingeAxis = hingeAxis;
    part.controlSign = controlSign;
    part.hideInCockpit = hideInCockpit;
    part.cockpitOnly = cockpitOnly;
    part.unlit = unlit;
    part.surface = surface;
    m_parts.push_back(std::move(part));
}
