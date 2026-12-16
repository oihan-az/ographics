#ifndef OGFX_GLFW_WINDOW_HPP
#define OGFX_GLFW_WINDOW_HPP

#ifdef _WIN32
#include "backends/win32/window_chrome.hpp"
#endif // _WIN32

struct GLFWwindow;

namespace oplatform
{

struct Window::Impl
{
    GLFWwindow* m_handle = nullptr;

    uint32_t m_width = 0;
    uint32_t m_height = 0;

    bool m_custom_title_bar = false;

#ifdef _WIN32
    win32::WindowChromeState m_chrome;
#endif // _WIN32
};

} // namespace oplatform

#endif // OGFX_GLFW_WINDOW_HPP
