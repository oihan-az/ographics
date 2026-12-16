#ifndef OPLATFORM_WIN32_WINDOW_CHROME_HPP
#define OPLATFORM_WIN32_WINDOW_CHROME_HPP

#include <oplatform/window.hpp>

struct GLFWwindow;

namespace oplatform::win32
{

struct WindowChromeState
{
    TitleBarRegions regions;

    bool maximize_pressed = false;
};

bool install_custom_title_bar(GLFWwindow* window, WindowChromeState& state);

bool uninstall_custom_title_bar(GLFWwindow* window, WindowChromeState& state);

TitleBarButtonState maximize_button_state(GLFWwindow* window, const WindowChromeState& state);

} // namespace oplatform::win32

#endif // OPLATFORM_WIN32_WINDOW_CHROME_HPP
