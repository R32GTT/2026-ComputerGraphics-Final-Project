#pragma once

#include "Camera.h"
#include "Shader.h"
#include "Window.h"

#include <memory>

class Mesh;

class App
{
public:
    App();
    ~App();

    App(const App&) = delete;
    App& operator=(const App&) = delete;

    void Initialize();
    void Run();

private:
    void Update(float deltaTime);
    void Render();
    void UpdateWindowTitle(float deltaTime);

    Window m_window;
    Shader m_shader;
    std::unique_ptr<Mesh> m_cube;
    std::unique_ptr<Mesh> m_grid;
    Camera m_camera;

    double m_lastTime = 0.0;
    float m_elapsedSeconds = 0.0f;
    float m_titleTimer = 0.0f;
    int m_fpsFrames = 0;
    float m_fpsElapsed = 0.0f;
    float m_displayedFps = 0.0f;
};
