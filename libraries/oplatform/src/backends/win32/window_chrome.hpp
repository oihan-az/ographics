#ifndef OPLATFORM_WIN32_WINDOW_CHROME_HPP
#define OPLATFORM_WIN32_WINDOW_CHROME_HPP

#include <oplatform/window.hpp>

struct GLFWwindow;

namespace oplatform::win32
{

bool install_custom_title_bar(GLFWwindow* window, TitleBarDragRegion& drag_region);

} // namespace oplatform::win32

#endif // OPLATFORM_WIN32_WINDOW_CHROME_HPP