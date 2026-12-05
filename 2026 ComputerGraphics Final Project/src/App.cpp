#include "App.h"

#include "Input.h"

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

    constexpr float kClearColor[3] = {0.018f, 0.055f, 0.12f};
}

App::App() = default;

App::~App() = default;

void App::Initialize()
{
    m_window.Create(1280, 720, "Ace Combat Prototype");
    glewExperimental = GL_TRUE;
    const GLenum glewStatus = glewInit();
    if (glewStatus != GLEW_OK)
    {
        throw std::runtime_error(
            "glewInit() failed: " + std::string(reinterpret_cast<const char*>(glewGetErrorString(glewStatus))));
    }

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

    const int width = m_window.FramebufferWidth();
    const int height = m_window.FramebufferHeight();
    m_sceneTarget.Create(width, height, true);
    m_gbuffer.Create(width, height);
    m_shadowMap.Create(2048);
    m_ssao.Initialize(width, height);
    m_bloom.Initialize(width, height);
    m_deferredLighting.Initialize();
    m_bloom.SetThreshold(1.0f);
    m_bloom.SetStrength(0.9f);
    m_bloom.SetExposure(1.0f);

    m_game.Initialize(width, height);
    m_window.SetCursorCaptured(true);

    std::cout << "[Game] Controls:\n"
              << "  W/S, A/D, Q/E : pitch, roll, yaw\n"
              << "  Shift/Ctrl    : throttle up/down\n"
              << "  Mouse         : pitch / roll\n"
              << "  LMB / F       : machine gun\n"
              << "  RMB / Space   : homing missile\n"
              << "  Tab           : cycle target\n"
              << "  C / G / H     : camera / gear / help\n"
              << "  R             : restart sortie\n"
              << "  Esc           : pause\n";

    m_window.SetTitle("Ace Combat Prototype | WASD + Mouse | LMB GUN | Space MSL | H HELP");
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
    Input& input = m_window.GetInput();

    const int viewKeys[8] = { GLFW_KEY_F1, GLFW_KEY_F2, GLFW_KEY_F3, GLFW_KEY_F4, GLFW_KEY_F5, GLFW_KEY_F6, GLFW_KEY_F7, GLFW_KEY_F8 };
    const char* viewNames[8] = { "Forward", "Deferred", "Albedo", "Normal", "Emissive", "Material", "Shadow", "AO" };
    for (int i = 0; i < 8; ++i)
    {
        if (input.WasKeyPressed(viewKeys[i]))
        {
            m_renderView = i;
            std::cout << "[Render] View: " << viewNames[i] << '\n';
        }
    }

    if (input.WasKeyPressed(GLFW_KEY_ESCAPE))
    {
        m_paused = !m_paused;
        m_window.SetCursorCaptured(!m_paused);
        return;
    }

    if (m_paused)
    {
        if (input.WasMouseButtonPressed(GLFW_MOUSE_BUTTON_LEFT))
        {
            m_paused = false;
            m_window.SetCursorCaptured(true);
        }
        return;
    }

    if (!m_window.IsCursorCaptured())
    {
        m_paused = true;
        return;
    }

    const int width = m_window.FramebufferWidth();
    const int height = m_window.FramebufferHeight();
    const glm::vec2 mouseDelta = input.MouseDelta();
    m_game.Update(deltaTime, input, mouseDelta, m_window.IsCursorCaptured(), width, height);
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
    m_gbuffer.EnsureSize(width, height);
    m_ssao.Resize(width, height);
    m_bloom.Resize(width, height);

    m_sceneTarget.Bind();
    glViewport(0, 0, width, height);
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    glClearColor(kClearColor[0], kClearColor[1], kClearColor[2], 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    if (m_renderView == 0)
    {
        m_game.RenderScene(width, height);
    }
    else
    {
        m_shadowMap.UpdateMatrix(m_game.GetCamera().Position(), m_game.LightDirection());
        m_shadowMap.Bind();
        glViewport(0, 0, m_shadowMap.Size(), m_shadowMap.Size());
        glClear(GL_DEPTH_BUFFER_BIT);
        m_game.RenderShadowCasters(m_shadowMap.LightViewProjection());
        glViewport(0, 0, width, height);
        m_gbuffer.Bind();
        glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        m_game.RenderGeometry(width, height);
        const Camera& camera = m_game.GetCamera();
        m_ssao.Compute(m_gbuffer, camera.View(), camera.Projection());


        m_sceneTarget.Bind();
        m_game.RenderSky();   // 하늘 먼저, 라이팅 패스는 하늘 픽셀(depth 1)을 discard

    if (m_renderView == 1 || m_renderView == 5 || m_renderView == 6 || m_renderView == 7)
    {
        const Camera& camera = m_game.GetCamera();
        LightingParams params;
        params.inverseViewProjection = glm::inverse(camera.ViewProjection());
        params.cameraPosition = camera.Position();
        params.lightDirection = m_game.LightDirection();
        params.fogColor = m_game.FogColor();
        params.fogDensity = m_game.FogDensity();
        params.lightViewProjection = m_shadowMap.LightViewProjection();
        params.shadowTexture = m_shadowMap.DepthTexture();
        params.shadowNormalOffset = m_shadowMap.TexelWorldSize() * 1.5f;
        params.aoTexture = m_ssao.AoTexture();
        params.debugView = (m_renderView == 5) ? 1 : (m_renderView == 6) ? 2 : (m_renderView == 7) ? 3 : 0;

        glDisable(GL_DEPTH_TEST);
        m_deferredLighting.Apply(m_gbuffer, params);
        glEnable(GL_DEPTH_TEST);

        glBindFramebuffer(GL_READ_FRAMEBUFFER, m_gbuffer.Handle());
        glBlitFramebuffer(0, 0, width, height, 0, 0, width, height, GL_DEPTH_BUFFER_BIT, GL_NEAREST);
    }
    else
    {
        glBindFramebuffer(GL_READ_FRAMEBUFFER, m_gbuffer.Handle());
        glReadBuffer(GL_COLOR_ATTACHMENT0 + (m_renderView - 2));
        glBlitFramebuffer(0, 0, width, height, 0, 0, width, height, GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT, GL_NEAREST);
    }
    m_sceneTarget.Bind();

        m_game.RenderForward(width, height);
    }

    m_bloom.Apply(m_sceneTarget.ColorTexture(), width, height);
    m_game.RenderHud(width, height, m_paused);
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
    title << "Ace Combat Prototype | "
          << static_cast<int>(m_displayedFps + 0.5f) << " FPS | "
          << m_window.FramebufferWidth() << 'x' << m_window.FramebufferHeight() << " | "
          << "WASD/Mouse | LMB GUN | Space MSL | C CAM | G GEAR | H HELP | Esc PAUSE";
    m_window.SetTitle(title.str());
}
