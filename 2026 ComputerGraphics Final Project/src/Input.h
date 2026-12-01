#pragma once

#include "GL.h"

#include <array>
#include <glm/glm.hpp>

class Input
{
public:
    bool IsKeyDown(int key) const;
    bool WasKeyPressed(int key) const;
    bool IsMouseButtonDown(int button) const;
    bool WasMouseButtonPressed(int button) const;

    glm::vec2 MouseDelta() const { return m_mouseDelta; }
    glm::vec2 ScrollDelta() const { return m_scrollDelta; }

    // Clears per-frame state. Call this once at the end of every frame.
    void EndFrame();

    // Clears all state, including held keys. Used when the window loses focus.
    void Clear();

    void SyncCursor(double x, double y);

    void OnKey(int key, int action);
    void OnMouseButton(int button, int action);
    void OnCursorPos(double x, double y);
    void OnScroll(double xOffset, double yOffset);

private:
    static constexpr int KeyCount = GLFW_KEY_LAST + 1;
    static constexpr int MouseButtonCount = GLFW_MOUSE_BUTTON_LAST + 1;

    std::array<bool, KeyCount> m_keysDown{};
    std::array<bool, KeyCount> m_keysPressed{};
    std::array<bool, MouseButtonCount> m_mouseDown{};
    std::array<bool, MouseButtonCount> m_mousePressed{};

    bool m_hasCursor = false;
    double m_lastCursorX = 0.0;
    double m_lastCursorY = 0.0;
    glm::vec2 m_mouseDelta{0.0f};
    glm::vec2 m_scrollDelta{0.0f};
};
