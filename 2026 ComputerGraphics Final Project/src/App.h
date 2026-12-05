#pragma once

#include "Bloom.h"
#include "Framebuffer.h"
#include "Gbuffer.h"
#include "ShadowMap.h"
#include "DeferredLighting.h"
#include "Ssao.h"
#include "Game.h"
#include "Window.h"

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
    Framebuffer m_sceneTarget;
    Gbuffer m_gbuffer;
    ShadowMap m_shadowMap;
    DeferredLighting m_deferredLighting;
    Ssao m_ssao;
    Bloom m_bloom;
    Game m_game;

    bool m_paused = false;
    int m_renderView = 0;
    double m_lastTime = 0.0;
    float m_titleTimer = 0.0f;
    int m_fpsFrames = 0;
    float m_fpsElapsed = 0.0f;
    float m_displayedFps = 0.0f;
};
