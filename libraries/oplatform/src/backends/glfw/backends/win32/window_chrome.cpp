#include "window_chrome.hpp"

#ifndef NOMINMAX
#define NOMINMAX
#endif // !defined(NOMINMAX)

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif // !defined(WIN32_LEAN_AND_MEAN)

// clang-format off
#include <Windows.h>
#include <Windowsx.h>
#include <CommCtrl.h>
#include <dwmapi.h>
// clang-format on

#define GLFW_EXPOSE_NATIVE_WIN32

#include <GLFW/glfw3.h>
#include <GLFW/glfw3native.h>

namespace
{

constexpr UINT_PTR subclass_id = 1;

bool contains(const oplatform::TitleBarRegion& region, const POINT& point)
{
    return point.x >= region.x && point.y >= region.y && point.x < region.x + region.width &&
           point.y < region.y + region.height;
}

LRESULT hit_test(HWND window, POINT point, const oplatform::TitleBarRegions& regions)
{
    ScreenToClient(window, &point);

    RECT client_rect{};
    GetClientRect(window, &client_rect);

    const bool maximized = IsZoomed(window);

    const LONG_PTR style = GetWindowLongPtrW(window, GWL_STYLE);

    const bool resizable = (style & WS_THICKFRAME) != 0;

    const bool maximizable = (style & WS_MAXIMIZEBOX) != 0;

    // Native resize borders
    if (!maximized && resizable)
    {
        const UINT dpi = GetDpiForWindow(window);
        const int padding = GetSystemMetricsForDpi(SM_CXPADDEDBORDER, dpi);

        const int border_x = GetSystemMetricsForDpi(SM_CXSIZEFRAME, dpi) + padding;
        const int border_y = GetSystemMetricsForDpi(SM_CYSIZEFRAME, dpi) + padding;

        const bool left = point.x < border_x;
        const bool right = point.x >= client_rect.right - border_x;
        const bool top = point.y < border_y;
        const bool bottom = point.y >= client_rect.bottom - border_y;

        if (top && left)
            return HTTOPLEFT;

        if (top && right)
            return HTTOPRIGHT;

        if (bottom && left)
            return HTBOTTOMLEFT;

        if (bottom && right)
            return HTBOTTOMRIGHT;

        if (left)
            return HTLEFT;

        if (right)
            return HTRIGHT;

        if (top)
            return HTTOP;

        if (bottom)
            return HTBOTTOM;
    }

    // Native maximize button and Windows Snap Layouts
    if (maximizable && contains(regions.maximize, point))
        return HTMAXBUTTON;

    // Native title bar dragging
    if (contains(regions.drag, point))
        return HTCAPTION;

    // Regular application content
    return HTCLIENT;
}

LRESULT CALLBACK window_proc(HWND window, UINT message, WPARAM w_param, LPARAM l_param, UINT_PTR id, DWORD_PTR ref_data)
{
    auto& state = *reinterpret_cast<oplatform::win32::WindowChromeState*>(ref_data);

    switch (message)
    {
    case WM_NCCALCSIZE:
    {
        // Extend the client area into the native window frame
        // This removes the standard Windows title bar
        RECT* rect = nullptr;

        if (w_param)
        {
            auto* params = reinterpret_cast<NCCALCSIZE_PARAMS*>(l_param);
            rect = &params->rgrc[0];
        }
        else
        {
            rect = reinterpret_cast<RECT*>(l_param);
        }

        // A maximized window must respect the monitor work area
        if (IsZoomed(window))
        {
            const HMONITOR monitor = MonitorFromWindow(window, MONITOR_DEFAULTTONEAREST);

            MONITORINFO info{};
            info.cbSize = sizeof(info);

            if (GetMonitorInfoW(monitor, &info))
            {
                RECT clipped_rect{};

                if (IntersectRect(&clipped_rect, rect, &info.rcWork))
                {
                    *rect = clipped_rect;
                }
            }
        }

        return 0;
    }

    case WM_NCHITTEST:
    {
        const POINT point{GET_X_LPARAM(l_param), GET_Y_LPARAM(l_param)};
        return hit_test(window, point, state.regions);
    }
    case WM_NCDESTROY:
        RemoveWindowSubclass(window, window_proc, id);
        break;

    // Maximize button pressed
    case WM_NCLBUTTONDOWN:
    case WM_NCLBUTTONDBLCLK:
    {
        if (w_param == HTMAXBUTTON)
        {
            SetCapture(window);

            state.maximize_pressed = GetCapture() == window;

            return 0;
        }

        break;
    }

    // Maximize button released
    case WM_LBUTTONUP:
    case WM_NCLBUTTONUP:
    {
        if (state.maximize_pressed)
        {
            POINT point{};

            const bool clicked = GetCursorPos(&point) && hit_test(window, point, state.regions) == HTMAXBUTTON;

            state.maximize_pressed = false;

            if (GetCapture() == window)
                ReleaseCapture();

            if (clicked)
            {
                const WPARAM command = IsZoomed(window) ? SC_RESTORE : SC_MAXIMIZE;

                PostMessageW(window, WM_SYSCOMMAND, command, 0);
            }

            return 0;
        }

        break;
    }

    // Interaction cancelled
    case WM_CANCELMODE:
    {
        if (state.maximize_pressed)
        {
            state.maximize_pressed = false;

            if (GetCapture() == window)
                ReleaseCapture();
        }

        break;
    }

    // Mouse capture lost
    case WM_CAPTURECHANGED:
    {
        state.maximize_pressed = false;

        break;
    }

    default:
        break;
    }

    // Preserve GLFW's native event handling
    return DefSubclassProc(window, message, w_param, l_param);
}

} // namespace

namespace oplatform::win32
{

bool install_custom_title_bar(GLFWwindow* window, WindowChromeState& state)
{
    const HWND handle = glfwGetWin32Window(window);
    if (!handle)
        return false;

    RECT client_rect{};
    GetClientRect(handle, &client_rect);

    if (!SetWindowSubclass(handle, window_proc, subclass_id, reinterpret_cast<DWORD_PTR>(&state)))
    {
        return false;
    }

    // Force Windows to recalculate the non-client area
    // Preserve the original client dimensions
    if (!SetWindowPos(handle, nullptr, 0, 0, client_rect.right - client_rect.left, client_rect.bottom - client_rect.top,
                      SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED))
    {
        RemoveWindowSubclass(handle, window_proc, subclass_id);

        return false;
    }

    // Request native rounded window corners
    const DWM_WINDOW_CORNER_PREFERENCE corner_preference = DWMWCP_ROUND;
    DwmSetWindowAttribute(handle, DWMWA_WINDOW_CORNER_PREFERENCE, &corner_preference, sizeof(corner_preference));

    return true;
}

bool uninstall_custom_title_bar(GLFWwindow* window, WindowChromeState& state)
{
    const HWND handle = glfwGetWin32Window(window);

    if (!handle)
        return false;

    if (state.maximize_pressed && GetCapture() == handle)
    {
        ReleaseCapture();
    }

    if (!RemoveWindowSubclass(handle, window_proc, subclass_id))
    {
        return false;
    }

    state = {};

    // Restore the standard non-client area
    SetWindowPos(handle, nullptr, 0, 0, 0, 0,
                 SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);

    // Restore the system's default corner preference
    const DWM_WINDOW_CORNER_PREFERENCE corner_preference = DWMWCP_DEFAULT;
    DwmSetWindowAttribute(handle, DWMWA_WINDOW_CORNER_PREFERENCE, &corner_preference, sizeof(corner_preference));

    return true;
}

TitleBarButtonState maximize_button_state(GLFWwindow* window, const WindowChromeState& state)
{
    const HWND handle = glfwGetWin32Window(window);

    if (!handle)
        return TitleBarButtonState::Normal;

    POINT point{};
    if (!GetCursorPos(&point))
        return TitleBarButtonState::Normal;

    if (WindowFromPoint(point) != handle)
        return TitleBarButtonState::Normal;

    const bool hovered = hit_test(handle, point, state.regions) == HTMAXBUTTON;
    if (!hovered)
        return TitleBarButtonState::Normal;

    return state.maximize_pressed ? TitleBarButtonState::Pressed : TitleBarButtonState::Hovered;
}

} // namespace oplatform::win32
