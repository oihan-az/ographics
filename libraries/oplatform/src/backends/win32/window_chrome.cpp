#include "window_chrome.hpp"

#ifndef NOMINMAX
#define NOMINMAX
#endif

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

// clang-format off
#include <Windows.h>
#include <Windowsx.h>
#include <CommCtrl.h>
// clang-format on

#define GLFW_EXPOSE_NATIVE_WIN32

#include <GLFW/glfw3.h>
#include <GLFW/glfw3native.h>

namespace
{

constexpr UINT_PTR subclass_id = 1;

bool contains(const oplatform::TitleBarDragRegion& region, const POINT& point)
{
    return point.x >= region.x && point.y >= region.y && point.x < region.x + region.width &&
           point.y < region.y + region.height;
}

LRESULT hit_test(HWND window, LPARAM l_param, const oplatform::TitleBarDragRegion& drag_region)
{
    POINT point{GET_X_LPARAM(l_param), GET_Y_LPARAM(l_param)};

    ScreenToClient(window, &point);

    RECT client_rect{};
    GetClientRect(window, &client_rect);

    const bool maximized = IsZoomed(window);
    const LONG_PTR style = GetWindowLongPtrW(window, GWL_STYLE);
    const bool resizable = (style & WS_THICKFRAME) != 0;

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

    // Native title bar dragging
    if (contains(drag_region, point))
        return HTCAPTION;

    // Regular application content
    return HTCLIENT;
}

LRESULT CALLBACK window_proc(HWND window, UINT message, WPARAM w_param, LPARAM l_param, UINT_PTR id, DWORD_PTR ref_data)
{
    const auto& drag_region = *reinterpret_cast<const oplatform::TitleBarDragRegion*>(ref_data);

    switch (message)
    {
    case WM_NCCALCSIZE:
    {
        // Extend the client area into the native window frame.
        // This removes the standard Windows title bar.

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

        // A maximized window must respect the monitor work area.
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
        return hit_test(window, l_param, drag_region);

    case WM_NCDESTROY:
        RemoveWindowSubclass(window, window_proc, id);
        break;

    default:
        break;
    }

    // Preserve GLFW's native event handling
    return DefSubclassProc(window, message, w_param, l_param);
}

} // namespace

namespace oplatform::win32
{

bool install_custom_title_bar(GLFWwindow* window, TitleBarDragRegion& drag_region)
{
    const HWND handle = glfwGetWin32Window(window);

    if (!handle)
        return false;

    RECT client_rect{};
    GetClientRect(handle, &client_rect);

    if (!SetWindowSubclass(handle, window_proc, subclass_id, reinterpret_cast<DWORD_PTR>(&drag_region)))
    {
        return false;
    }

    // Force Windows to recalculate the non-client area.
    // Preserve the original client dimensions.
    if (!SetWindowPos(handle, nullptr, 0, 0, client_rect.right - client_rect.left, client_rect.bottom - client_rect.top,
                      SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED))
    {
        RemoveWindowSubclass(handle, window_proc, subclass_id);

        return false;
    }

    return true;
}

} // namespace oplatform::win32