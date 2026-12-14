/**
 * @file window.cpp
 * @brief GLFW-based window implementation.
 */

#include <oplatform/window.hpp>

#include <debug.hpp>

#include "glfw_window.hpp"

#include <GLFW/glfw3.h>

#include <stdexcept>

#ifdef _WIN32
#include "backends/win32/window_chrome.hpp"
#endif

namespace oplatform
{

Window::Window(const WindowDesc& desc) : m_impl(std::make_unique<Impl>())
{
    // Don't create OpenGL context
    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    glfwWindowHint(GLFW_RESIZABLE, desc.resizable ? GLFW_TRUE : GLFW_FALSE);

    GLFWmonitor* monitor = nullptr;
    if (desc.fullscreen)
    {
        monitor = glfwGetPrimaryMonitor();
    }

    OPLATFORM_LOG("Creating GLFW window");

    // Create the GLFW window
    m_impl->m_handle = glfwCreateWindow(static_cast<int>(desc.width), static_cast<int>(desc.height), desc.title.c_str(),
                                       monitor, nullptr);

    // Check window creation
    if (!m_impl->m_handle)
    {
        OPLATFORM_LOG_ERROR("Failed to create GLFW window");
        throw std::runtime_error("Failed to create window.");
    }

#ifdef _WIN32
    if (desc.custom_title_bar && !desc.fullscreen)
    {
        m_impl->m_custom_title_bar = win32::install_custom_title_bar(m_impl->m_handle, m_impl->m_chrome);

        if (!m_impl->m_custom_title_bar)
        {
            OPLATFORM_LOG_ERROR("Failed to install custom title bar");
        }
    }
#endif

    OPLATFORM_LOG("GLFW window created");

    // Save window data
    m_impl->m_width = desc.width;
    m_impl->m_height = desc.height;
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

    // Update the window size
    int width = 0;
    int height = 0;
    glfwGetWindowSize(m_impl->m_handle, &width, &height);
    m_impl->m_width = static_cast<uint32_t>(width);
    m_impl->m_height = static_cast<uint32_t>(height);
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
#endif
}

TitleBarButtonState Window::title_bar_maximize_button_state() const
{
#ifdef _WIN32
    if (m_impl->m_custom_title_bar)
    {
        return win32::maximize_button_state(m_impl->m_handle, m_impl->m_chrome);
    }
#endif

    return TitleBarButtonState::Normal;
}

} // namespace oplatform