/**
 * @file window.cpp
 * @brief GLFW-based window implementation.
 */

#include <oplatform/window.hpp>

#include <debug.hpp>

#include "glfw_window.hpp"

#include <GLFW/glfw3.h>

#include <stdexcept>
#include <algorithm>
#include <limits>

#ifdef _WIN32
#include "backends/win32/window_chrome.hpp"
#endif // _WIN32

namespace oplatform
{

Window::Window(const WindowDesc& desc) : m_impl(std::make_unique<Impl>())
{
    if (desc.width == 0 || desc.height == 0 || desc.width > static_cast<uint32_t>(std::numeric_limits<int>::max()) ||
        desc.height > static_cast<uint32_t>(std::numeric_limits<int>::max()))
    {
        throw std::invalid_argument("Invalid window dimensions");
    }

    if (desc.custom_title_bar && !desc.decorated && !desc.fullscreen)
    {
        throw std::invalid_argument("Custom title bar requires a decorated window");
    }

    // Window hints persist between GLFW window creations
    glfwDefaultWindowHints();

    // Don't create an OpenGL context
    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    glfwWindowHint(GLFW_RESIZABLE, desc.resizable ? GLFW_TRUE : GLFW_FALSE);
    glfwWindowHint(GLFW_DECORATED, desc.decorated ? GLFW_TRUE : GLFW_FALSE);
    glfwWindowHint(GLFW_FLOATING, desc.floating ? GLFW_TRUE : GLFW_FALSE);

    // Configure the window before making it visible
    glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);

    GLFWmonitor* monitor = nullptr;

    if (desc.fullscreen)
    {
        monitor = glfwGetPrimaryMonitor();
    }

    OPLATFORM_LOG("Creating GLFW window");

    m_impl->m_handle = glfwCreateWindow(static_cast<int>(desc.width), static_cast<int>(desc.height), desc.title.c_str(),
                                        monitor, nullptr);

    if (!m_impl->m_handle)
    {
        OPLATFORM_LOG_ERROR("Failed to create GLFW window");

        throw std::runtime_error("Failed to create window.");
    }

    if (!desc.fullscreen)
    {
        set_custom_title_bar(desc.custom_title_bar);

        if (desc.centered)
        {
            center();
        }

        if (desc.visible)
        {
            show();
        }
    }

    update_size();

    OPLATFORM_LOG("GLFW window created");
}

Window::~Window()
{
    if (m_impl && m_impl->m_handle)
    {
        // Destroy the window
        glfwDestroyWindow(m_impl->m_handle);

        OPLATFORM_LOG("GLFW window destroyed");
    }
}

Window::Window(Window&& other) noexcept = default;

Window& Window::operator=(Window&& other) noexcept = default;

void Window::poll_events()
{
    glfwPollEvents();

    update_size();
}

bool Window::is_focused() const
{
    return glfwGetWindowAttrib(m_impl->m_handle, GLFW_FOCUSED) == GLFW_TRUE;
}

void Window::set_cursor_captured(bool captured)
{
    auto* window = m_impl->m_handle;
    const bool currently_captured = glfwGetInputMode(window, GLFW_CURSOR) == GLFW_CURSOR_DISABLED;
    if (currently_captured != captured)
        glfwSetInputMode(window, GLFW_CURSOR, captured ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
}

bool Window::should_close() const
{
    return glfwWindowShouldClose(m_impl->m_handle);
}

uint32_t Window::width() const
{
    return m_impl->m_width;
}

uint32_t Window::height() const
{
    return m_impl->m_height;
}

void Window::minimize()
{
    glfwIconifyWindow(m_impl->m_handle);
}

void Window::maximize()
{
    glfwMaximizeWindow(m_impl->m_handle);
}

void Window::restore()
{
    glfwRestoreWindow(m_impl->m_handle);
}

void Window::request_close()
{
    glfwSetWindowShouldClose(m_impl->m_handle, GLFW_TRUE);
}

void Window::cancel_close()
{
    glfwSetWindowShouldClose(m_impl->m_handle, GLFW_FALSE);
}

bool Window::is_maximized() const
{
    return glfwGetWindowAttrib(m_impl->m_handle, GLFW_MAXIMIZED) == GLFW_TRUE;
}

bool Window::has_custom_title_bar() const
{
    return m_impl->m_custom_title_bar;
}

void Window::set_title_bar_regions(const TitleBarRegions& regions)
{
#ifdef _WIN32
    m_impl->m_chrome.regions = regions;
#else
    (void)regions;
#endif // _WIN32
}

TitleBarButtonState Window::title_bar_maximize_button_state() const
{
#ifdef _WIN32
    if (m_impl->m_custom_title_bar)
    {
        return win32::maximize_button_state(m_impl->m_handle, m_impl->m_chrome);
    }
#endif // _WIN32

    return TitleBarButtonState::Normal;
}

void Window::set_custom_title_bar(bool enabled)
{
#ifdef _WIN32

    if (m_impl->m_custom_title_bar == enabled)
        return;

    if (enabled)
    {
        m_impl->m_chrome = {};

        m_impl->m_custom_title_bar = win32::install_custom_title_bar(m_impl->m_handle, m_impl->m_chrome);

        if (!m_impl->m_custom_title_bar)
        {
            OPLATFORM_LOG_ERROR("Failed to install custom title bar");
        }
    }
    else
    {
        if (win32::uninstall_custom_title_bar(m_impl->m_handle, m_impl->m_chrome))
        {
            m_impl->m_custom_title_bar = false;
        }
        else
        {
            OPLATFORM_LOG_ERROR("Failed to uninstall custom title bar");
        }
    }

#else

    (void)enabled;

#endif // _WIN32
}

void Window::update_size()
{
    int width = 0;
    int height = 0;
    glfwGetWindowSize(m_impl->m_handle, &width, &height);

    m_impl->m_width = static_cast<uint32_t>(std::max(0, width));
    m_impl->m_height = static_cast<uint32_t>(std::max(0, height));
}

void Window::configure(const WindowConfig& config)
{
    if (glfwGetWindowMonitor(m_impl->m_handle))
    {
        throw std::logic_error("Runtime configuration requires a windowed window");
    }

    if (config.width == 0 || config.height == 0 ||
        config.width > static_cast<uint32_t>(std::numeric_limits<int>::max()) ||
        config.height > static_cast<uint32_t>(std::numeric_limits<int>::max()))
    {
        throw std::invalid_argument("Invalid window dimensions");
    }

    if (config.custom_title_bar && !config.decorated)
    {
        throw std::invalid_argument("Custom title bar requires a decorated window");
    }

    GLFWwindow* window = m_impl->m_handle;

    // Restore the window before changing its dimensions
    if (glfwGetWindowAttrib(window, GLFW_MAXIMIZED) || glfwGetWindowAttrib(window, GLFW_ICONIFIED))
    {
        glfwRestoreWindow(window);
    }

    // Remove custom chrome while modifying native
    // window decorations and dimensions
    set_custom_title_bar(false);

    if (m_impl->m_custom_title_bar)
    {
        throw std::runtime_error("Failed to remove existing custom title bar");
    }

    // Window properties
    glfwSetWindowTitle(window, config.title.c_str());

    glfwSetWindowAttrib(window, GLFW_DECORATED, config.decorated ? GLFW_TRUE : GLFW_FALSE);

    glfwSetWindowAttrib(window, GLFW_RESIZABLE, config.resizable ? GLFW_TRUE : GLFW_FALSE);

    glfwSetWindowAttrib(window, GLFW_FLOATING, config.floating ? GLFW_TRUE : GLFW_FALSE);

    // Set the client dimensions before installing
    // the custom native window chrome
    glfwSetWindowSize(window, static_cast<int>(config.width), static_cast<int>(config.height));

    set_custom_title_bar(config.custom_title_bar);

    update_size();
}

void Window::center()
{
    if (glfwGetWindowMonitor(m_impl->m_handle))
        return;

    GLFWmonitor* monitor = glfwGetPrimaryMonitor();
    if (!monitor)
        return;

    int monitor_x = 0;
    int monitor_y = 0;

    int monitor_width = 0;
    int monitor_height = 0;

    glfwGetMonitorWorkarea(monitor, &monitor_x, &monitor_y, &monitor_width, &monitor_height);

    int window_width = 0;
    int window_height = 0;

    glfwGetWindowSize(m_impl->m_handle, &window_width, &window_height);

    const int x = monitor_x + (monitor_width - window_width) / 2;

    const int y = monitor_y + (monitor_height - window_height) / 2;

    glfwSetWindowPos(m_impl->m_handle, x, y);
}

void Window::show()
{
    glfwShowWindow(m_impl->m_handle);
}

void Window::hide()
{
    glfwHideWindow(m_impl->m_handle);
}

bool Window::is_visible() const
{
    return glfwGetWindowAttrib(m_impl->m_handle, GLFW_VISIBLE) == GLFW_TRUE;
}

} // namespace oplatform
