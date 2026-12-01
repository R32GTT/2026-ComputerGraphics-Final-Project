#include "Window.h"

#include <iostream>
#include <stdexcept>

Window::~Window()
{
    if (m_handle != nullptr)
    {
        glfwDestroyWindow(m_handle);
        m_handle = nullptr;
    }
    glfwTerminate();
}

void Window::Create(int width, int height, const std::string& title)
{
    glfwSetErrorCallback(ErrorCallback);

    if (glfwInit() == GLFW_FALSE)
    {
        throw std::runtime_error("glfwInit() failed.");
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);
    glfwWindowHint(GLFW_SAMPLES, 4);

    m_handle = glfwCreateWindow(width, height, title.c_str(), nullptr, nullptr);
    if (m_handle == nullptr)
    {
        throw std::runtime_error("Failed to create the GLFW window with an OpenGL 3.3 core context.");
    }

    glfwMakeContextCurrent(m_handle);
    glfwSwapInterval(1);
    glfwSetWindowSizeLimits(m_handle, 640, 360, GLFW_DONT_CARE, GLFW_DONT_CARE);

    glfwSetWindowUserPointer(m_handle, this);
    glfwSetFramebufferSizeCallback(m_handle, FramebufferSizeCallback);
    glfwSetKeyCallback(m_handle, KeyCallback);
    glfwSetMouseButtonCallback(m_handle, MouseButtonCallback);
    glfwSetCursorPosCallback(m_handle, CursorPositionCallback);
    glfwSetScrollCallback(m_handle, ScrollCallback);
    glfwSetWindowFocusCallback(m_handle, FocusCallback);

    glfwGetFramebufferSize(m_handle, &m_framebufferWidth, &m_framebufferHeight);
    glfwSetWindowTitle(m_handle, title.c_str());
}

void Window::PollEvents()
{
    glfwPollEvents();
}

void Window::SwapBuffers()
{
    if (m_handle != nullptr)
    {
        glfwSwapBuffers(m_handle);
    }
}

bool Window::ShouldClose() const
{
    return m_handle == nullptr || glfwWindowShouldClose(m_handle) == GLFW_TRUE;
}

void Window::RequestClose()
{
    if (m_handle != nullptr)
    {
        glfwSetWindowShouldClose(m_handle, GLFW_TRUE);
    }
}

void Window::SetTitle(const std::string& title)
{
    if (m_handle != nullptr)
    {
        glfwSetWindowTitle(m_handle, title.c_str());
    }
}

void Window::SetCursorCaptured(bool captured)
{
    if (m_handle == nullptr || m_cursorCaptured == captured)
    {
        return;
    }

    m_cursorCaptured = captured;
    glfwSetInputMode(m_handle, GLFW_CURSOR, captured ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);

    // Discard any cursor jump caused by switching between normal and disabled modes.
    double cursorX = 0.0;
    double cursorY = 0.0;
    glfwGetCursorPos(m_handle, &cursorX, &cursorY);
    m_input.SyncCursor(cursorX, cursorY);
}

float Window::AspectRatio() const
{
    if (m_framebufferHeight <= 0)
    {
        return 16.0f / 9.0f;
    }
    return static_cast<float>(m_framebufferWidth) / static_cast<float>(m_framebufferHeight);
}

void Window::ErrorCallback(int error, const char* description)
{
    std::cerr << "[GLFW] Error " << error << ": " << (description != nullptr ? description : "(null)") << '\n';
}

void Window::FramebufferSizeCallback(GLFWwindow* window, int width, int height)
{
    auto* self = static_cast<Window*>(glfwGetWindowUserPointer(window));
    if (self != nullptr)
    {
        self->m_framebufferWidth = width;
        self->m_framebufferHeight = height;
    }
}

void Window::KeyCallback(GLFWwindow* window, int key, int scancode, int action, int mods)
{
    (void)scancode;
    (void)mods;

    auto* self = static_cast<Window*>(glfwGetWindowUserPointer(window));
    if (self != nullptr)
    {
        self->m_input.OnKey(key, action);
    }
}

void Window::MouseButtonCallback(GLFWwindow* window, int button, int action, int mods)
{
    (void)mods;

    auto* self = static_cast<Window*>(glfwGetWindowUserPointer(window));
    if (self != nullptr)
    {
        self->m_input.OnMouseButton(button, action);
    }
}

void Window::CursorPositionCallback(GLFWwindow* window, double x, double y)
{
    auto* self = static_cast<Window*>(glfwGetWindowUserPointer(window));
    if (self != nullptr)
    {
        self->m_input.OnCursorPos(x, y);
    }
}

void Window::ScrollCallback(GLFWwindow* window, double xOffset, double yOffset)
{
    auto* self = static_cast<Window*>(glfwGetWindowUserPointer(window));
    if (self != nullptr)
    {
        self->m_input.OnScroll(xOffset, yOffset);
    }
}

void Window::FocusCallback(GLFWwindow* window, int focused)
{
    auto* self = static_cast<Window*>(glfwGetWindowUserPointer(window));
    if (self == nullptr)
    {
        return;
    }

    if (focused == GLFW_FALSE)
    {
        // Do not keep keys or the cursor captured while the app is in the background.
        self->SetCursorCaptured(false);
        self->m_input.Clear();
    }
}
