#pragma once

#include "GL.h"
#include "Input.h"

#include <string>

class Window
{
public:
    Window() = default;
    ~Window();

    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    void Create(int width, int height, const std::string& title);

    void PollEvents();
    void SwapBuffers();

    bool ShouldClose() const;
    void RequestClose();
    void SetTitle(const std::string& title);

    void SetCursorCaptured(bool captured);
    bool IsCursorCaptured() const { return m_cursorCaptured; }

    Input& GetInput() { return m_input; }
    const Input& GetInput() const { return m_input; }

    GLFWwindow* Handle() const { return m_handle; }
    int FramebufferWidth() const { return m_framebufferWidth; }
    int FramebufferHeight() const { return m_framebufferHeight; }
    float AspectRatio() const;

private:
    static void ErrorCallback(int error, const char* description);
    static void FramebufferSizeCallback(GLFWwindow* window, int width, int height);
    static void KeyCallback(GLFWwindow* window, int key, int scancode, int action, int mods);
    static void MouseButtonCallback(GLFWwindow* window, int button, int action, int mods);
    static void CursorPositionCallback(GLFWwindow* window, double x, double y);
    static void ScrollCallback(GLFWwindow* window, double xOffset, double yOffset);
    static void FocusCallback(GLFWwindow* window, int focused);

    GLFWwindow* m_handle = nullptr;
    Input m_input;
    int m_framebufferWidth = 0;
    int m_framebufferHeight = 0;
    bool m_cursorCaptured = false;
};
