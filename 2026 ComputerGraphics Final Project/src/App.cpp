#include "App.h"

#include "Assets.h"
#include "Input.h"
#include "Mesh.h"

#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

namespace
{
    void APIENTRY OpenGLDebugCallback(
        GLenum source,
        GLenum type,
        GLuint id,
        GLenum severity,
        GLsizei length,
        const GLchar* message,
        const void* userParam)
    {
        (void)source;
        (void)type;
        (void)id;
        (void)length;
        (void)userParam;

        if (severity == GL_DEBUG_SEVERITY_NOTIFICATION)
        {
            return;
        }

        std::cerr << "[OpenGL] " << (message != nullptr ? message : "(null)") << '\n';
    }

    const char* SafeGlString(GLenum name)
    {
        const GLubyte* value = glGetString(name);
        return value != nullptr ? reinterpret_cast<const char*>(value) : "(unknown)";
    }
}

App::App() = default;

App::~App() = default;

void App::Initialize()
{
    m_window.Create(1280, 720, "OpenGL Framework");

    glewExperimental = GL_TRUE;
    const GLenum glewStatus = glewInit();
    if (glewStatus != GLEW_OK)
    {
        throw std::runtime_error(
            "glewInit() failed: " + std::string(reinterpret_cast<const char*>(glewGetErrorString(glewStatus))));
    }

    // GLEW can leave GL_INVALID_ENUM behind on core profiles. Clear that one-time noise.
    while (glGetError() != GL_NO_ERROR)
    {
    }

    std::cout << "[OpenGL] Vendor: " << SafeGlString(GL_VENDOR) << '\n';
    std::cout << "[OpenGL] Renderer: " << SafeGlString(GL_RENDERER) << '\n';
    std::cout << "[OpenGL] Version: " << SafeGlString(GL_VERSION) << '\n';
    std::cout << "[OpenGL] GLSL: " << SafeGlString(GL_SHADING_LANGUAGE_VERSION) << '\n';
    std::cout << "[GLEW] " << reinterpret_cast<const char*>(glewGetString(GLEW_VERSION)) << '\n';

#ifndef NDEBUG
    if (GLEW_KHR_debug)
    {
        glEnable(GL_DEBUG_OUTPUT);
        glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
        glDebugMessageCallback(OpenGLDebugCallback, nullptr);
    }
#endif

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glFrontFace(GL_CCW);
    glEnable(GL_MULTISAMPLE);

    m_shader.LoadFromFiles(
        Assets::Get("shaders/basic.vert").string(),
        Assets::Get("shaders/basic.frag").string());

    m_cube = std::make_unique<Mesh>(Mesh::CreateCube(2.0f));
    m_grid = std::make_unique<Mesh>(Mesh::CreateGrid(40.0f, 2.0f));

    m_camera.SetPosition(glm::vec3(9.0f, 6.0f, 15.0f));
    m_camera.SetLookAt(glm::vec3(0.0f, 1.2f, 0.0f));

    const int sceneWidth = m_window.FramebufferWidth();
    const int sceneHeight = m_window.FramebufferHeight();
    m_sceneTarget.Create(sceneWidth, sceneHeight, true);

    m_bloom.Initialize(sceneWidth, sceneHeight);
    m_bloom.SetThreshold(1.0f);
    m_bloom.SetStrength(0.85f);
    m_bloom.SetExposure(1.0f);

    std::cout << "[Framework] Controls:\n"
              << "  RMB (hold) : look around\n"
              << "  W/A/S/D    : move\n"
              << "  Q/E        : down/up\n"
              << "  Shift      : move faster\n"
              << "  ESC        : release cursor, then quit\n";

    m_window.SetTitle(
        "OpenGL Framework | HDR Bloom | RMB look | WASD move | Q/E down/up | Shift fast | ESC quit");
}

void App::Run()
{
    m_lastTime = glfwGetTime();

    while (!m_window.ShouldClose())
    {
        m_window.PollEvents();

        const double now = glfwGetTime();
        const float deltaTime = std::clamp(
            static_cast<float>(now - m_lastTime),
            0.0f,
            0.1f);
        m_lastTime = now;

        Update(deltaTime);
        Render();
        m_window.SwapBuffers();
        m_window.GetInput().EndFrame();
    }
}

void App::Update(float deltaTime)
{
    m_elapsedSeconds += deltaTime;
    Input& input = m_window.GetInput();

    if (input.WasKeyPressed(GLFW_KEY_ESCAPE))
    {
        if (m_window.IsCursorCaptured())
        {
            m_window.SetCursorCaptured(false);
        }
        else
        {
            m_window.RequestClose();
            return;
        }
    }

    const bool lookHeld = input.IsMouseButtonDown(GLFW_MOUSE_BUTTON_RIGHT);
    if (lookHeld != m_window.IsCursorCaptured())
    {
        m_window.SetCursorCaptured(lookHeld);
    }

    if (lookHeld)
    {
        const glm::vec2 mouseDelta = input.MouseDelta();
        m_camera.Rotate(mouseDelta.x, mouseDelta.y);
    }

    glm::vec3 movement(0.0f);
    if (input.IsKeyDown(GLFW_KEY_W))
    {
        movement += m_camera.Forward();
    }
    if (input.IsKeyDown(GLFW_KEY_S))
    {
        movement -= m_camera.Forward();
    }
    if (input.IsKeyDown(GLFW_KEY_D))
    {
        movement += m_camera.Right();
    }
    if (input.IsKeyDown(GLFW_KEY_A))
    {
        movement -= m_camera.Right();
    }
    if (input.IsKeyDown(GLFW_KEY_E))
    {
        movement += glm::vec3(0.0f, 1.0f, 0.0f);
    }
    if (input.IsKeyDown(GLFW_KEY_Q))
    {
        movement -= glm::vec3(0.0f, 1.0f, 0.0f);
    }

    if (glm::length(movement) > 0.0001f)
    {
        const bool fast =
            input.IsKeyDown(GLFW_KEY_LEFT_SHIFT) || input.IsKeyDown(GLFW_KEY_RIGHT_SHIFT);
        const float speed = fast ? 30.0f : 10.0f;
        m_camera.SetPosition(
            m_camera.Position() + glm::normalize(movement) * speed * deltaTime);
    }

    m_camera.SetAspectRatio(m_window.AspectRatio());
    UpdateWindowTitle(deltaTime);
}

void App::Render()
{
    const int width = m_window.FramebufferWidth();
    const int height = m_window.FramebufferHeight();
    if (width <= 0 || height <= 0)
    {
        return;
    }

    m_sceneTarget.EnsureSize(width, height);
    m_bloom.Resize(width, height);

    m_sceneTarget.Bind();
    glViewport(0, 0, width, height);
    glEnable(GL_DEPTH_TEST);
    glClearColor(0.006f, 0.009f, 0.018f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    m_shader.Bind();
    m_shader.SetMat4("uViewProjection", m_camera.ViewProjection());
    m_shader.SetVec3("uCameraPosition", m_camera.Position());
    m_shader.SetVec3("uLightDirection", glm::normalize(glm::vec3(0.45f, 0.85f, 0.30f)));

    const glm::mat4 identity(1.0f);

    // Ground grid. Unlit so it stays readable from any angle.
    m_shader.SetMat4("uModel", identity);
    m_shader.SetMat3("uNormalMatrix", glm::mat3(1.0f));
    m_shader.SetVec3("uBaseColor", glm::vec3(0.025f, 0.085f, 0.095f));
    m_shader.SetVec3("uEmissive", glm::vec3(0.0f));
    m_shader.SetBool("uUseLighting", false);
    m_grid->Draw();

    // A floating cube proves that the camera, depth test, culling and lighting work.
    glm::mat4 cubeModel = glm::translate(identity, glm::vec3(0.0f, 1.35f, 0.0f));
    cubeModel = glm::rotate(cubeModel, m_elapsedSeconds * 0.45f, glm::vec3(0.0f, 1.0f, 0.0f));
    cubeModel = glm::rotate(cubeModel, 0.18f, glm::vec3(1.0f, 0.0f, 0.0f));

    m_shader.SetMat4("uModel", cubeModel);
    m_shader.SetMat3("uNormalMatrix", glm::transpose(glm::inverse(glm::mat3(cubeModel))));
    m_shader.SetVec3("uBaseColor", glm::vec3(0.17f, 0.38f, 0.62f));
    m_shader.SetVec3("uEmissive", glm::vec3(0.0f));
    m_shader.SetBool("uUseLighting", true);
    m_cube->Draw();

    // HDR emissive marker. Values above 1.0 survive the threshold and produce bloom.
    glm::mat4 beaconModel = glm::translate(identity, glm::vec3(3.8f, 3.4f, 1.0f));
    beaconModel = glm::rotate(beaconModel, m_elapsedSeconds * 0.9f, glm::vec3(0.0f, 1.0f, 0.0f));
    beaconModel = glm::scale(beaconModel, glm::vec3(0.25f));

    m_shader.SetMat4("uModel", beaconModel);
    m_shader.SetMat3("uNormalMatrix", glm::transpose(glm::inverse(glm::mat3(beaconModel))));
    m_shader.SetVec3("uBaseColor", glm::vec3(0.0f));
    m_shader.SetVec3("uEmissive", glm::vec3(8.0f, 3.2f, 1.0f));
    m_shader.SetBool("uUseLighting", false);
    m_cube->Draw();

    Shader::Unbind();

    // Bright pass -> separable Gaussian blur -> ACES tone map + bloom composite.
    m_bloom.Apply(m_sceneTarget.ColorTexture(), width, height);
}

void App::UpdateWindowTitle(float deltaTime)
{
    m_titleTimer += deltaTime;
    m_fpsFrames += 1;
    m_fpsElapsed += deltaTime;

    if (m_fpsElapsed >= 0.5f)
    {
        m_displayedFps = static_cast<float>(m_fpsFrames) / m_fpsElapsed;
        m_fpsFrames = 0;
        m_fpsElapsed = 0.0f;
    }

    if (m_titleTimer < 0.5f)
    {
        return;
    }

    m_titleTimer = 0.0f;

    std::ostringstream title;
    title << "OpenGL Framework | HDR Bloom | "
          << static_cast<int>(m_displayedFps + 0.5f) << " FPS | "
          << m_window.FramebufferWidth() << 'x' << m_window.FramebufferHeight() << " | "
          << "RMB look | WASD move | Q/E down/up | Shift fast | ESC quit";
    m_window.SetTitle(title.str());
}
