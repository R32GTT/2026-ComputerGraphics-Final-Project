#include "Input.h"

bool Input::IsKeyDown(int key) const
{
    return key >= 0 && key < KeyCount && m_keysDown[static_cast<std::size_t>(key)];
}

bool Input::WasKeyPressed(int key) const
{
    return key >= 0 && key < KeyCount && m_keysPressed[static_cast<std::size_t>(key)];
}

bool Input::IsMouseButtonDown(int button) const
{
    return button >= 0 && button < MouseButtonCount &&
        m_mouseDown[static_cast<std::size_t>(button)];
}

bool Input::WasMouseButtonPressed(int button) const
{
    return button >= 0 && button < MouseButtonCount &&
        m_mousePressed[static_cast<std::size_t>(button)];
}

void Input::EndFrame()
{
    m_keysPressed.fill(false);
    m_mousePressed.fill(false);
    m_mouseDelta = glm::vec2(0.0f);
    m_scrollDelta = glm::vec2(0.0f);
}

void Input::Clear()
{
    m_keysDown.fill(false);
    m_keysPressed.fill(false);
    m_mouseDown.fill(false);
    m_mousePressed.fill(false);
    m_mouseDelta = glm::vec2(0.0f);
    m_scrollDelta = glm::vec2(0.0f);
}

void Input::SyncCursor(double x, double y)
{
    m_lastCursorX = x;
    m_lastCursorY = y;
    m_hasCursor = true;
    m_mouseDelta = glm::vec2(0.0f);
}

void Input::OnKey(int key, int action)
{
    if (key < 0 || key >= KeyCount)
    {
        return;
    }

    const std::size_t index = static_cast<std::size_t>(key);
    if (action == GLFW_PRESS)
    {
        m_keysDown[index] = true;
        m_keysPressed[index] = true;
    }
    else if (action == GLFW_RELEASE)
    {
        m_keysDown[index] = false;
    }
}

void Input::OnMouseButton(int button, int action)
{
    if (button < 0 || button >= MouseButtonCount)
    {
        return;
    }

    const std::size_t index = static_cast<std::size_t>(button);
    if (action == GLFW_PRESS)
    {
        m_mouseDown[index] = true;
        m_mousePressed[index] = true;
    }
    else if (action == GLFW_RELEASE)
    {
        m_mouseDown[index] = false;
    }
}

void Input::OnCursorPos(double x, double y)
{
    if (!m_hasCursor)
    {
        m_lastCursorX = x;
        m_lastCursorY = y;
        m_hasCursor = true;
        return;
    }

    m_mouseDelta.x += static_cast<float>(x - m_lastCursorX);
    m_mouseDelta.y += static_cast<float>(y - m_lastCursorY);
    m_lastCursorX = x;
    m_lastCursorY = y;
}

void Input::OnScroll(double xOffset, double yOffset)
{
    m_scrollDelta.x += static_cast<float>(xOffset);
    m_scrollDelta.y += static_cast<float>(yOffset);
}
