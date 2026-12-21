/**
 * @file window.hpp
 * @brief Platform-independent window abstraction.
 */

#ifndef OPLATFORM_WINDOW_HPP
#define OPLATFORM_WINDOW_HPP

#include <ogfx/surface.hpp>

#include <cstdint>
#include <memory>
#include <string>

namespace ogfx
{

class Instance;

} // namespace ogfx

namespace oplatform
{

namespace glfw
{

class GLFWAccess;

} // namespace glfw

struct WindowDesc
{
    uint32_t width = 1280;
    uint32_t height = 720;

    std::string title = "ographics";

    bool resizable = true;
    bool fullscreen = false;

    bool custom_title_bar = false;

    bool decorated = true;
    bool floating = false;
    bool visible = true;
    bool centered = false;
};

struct WindowConfig
{
    uint32_t width = 1280;
    uint32_t height = 720;

    std::string title = "ographics";

    bool resizable = true;
    bool decorated = true;
    bool floating = false;

    bool custom_title_bar = false;
};

struct TitleBarRegion
{
    float x = 0.0f;
    float y = 0.0f;

    float width = 0.0f;
    float height = 0.0f;
};

struct TitleBarRegions
{
    TitleBarRegion drag;
    TitleBarRegion maximize;
};

enum class TitleBarButtonState
{
    Normal,
    Hovered,
    Pressed
};

/**
 * @brief Represents an application window.
 *
 * Window provides a platform-independent interface for creating and
 * interacting with application windows.
 *
 * A valid oplatform::Runtime must exist before creating a Window and
 * must outlive all Window instances.
 */
class Window
{
  public:
    /**
     * @brief Creates a window from the given description.
     *
     * @param desc Properties used to configure the window.
     *
     * @throws std::runtime_error if the window cannot be created.
     */
    explicit Window(const WindowDesc& desc);
    ~Window();

    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    Window(Window&&) noexcept;
    Window& operator=(Window&&) noexcept;

    void poll_events();

    [[nodiscard]] bool is_focused() const;
    void set_cursor_captured(bool captured);

    [[nodiscard]] ogfx::Surface create_surface(const ogfx::Instance& instance) const;

    [[nodiscard]] bool should_close() const;
    [[nodiscard]] uint32_t width() const;
    [[nodiscard]] uint32_t height() const;

    void minimize();
    void maximize();
    void restore();
    void request_close();
    void cancel_close();

    [[nodiscard]] bool is_maximized() const;
    [[nodiscard]] bool has_custom_title_bar() const;

    void set_title_bar_regions(const TitleBarRegions& regions);
    [[nodiscard]] TitleBarButtonState title_bar_maximize_button_state() const;

    // Runtime configuration
    void configure(const WindowConfig& config);

    void center();

    void show();
    void hide();

    [[nodiscard]] bool is_visible() const;

  private:
    friend class glfw::GLFWAccess;

    struct Impl;
    std::unique_ptr<Impl> m_impl;

    void update_size();

    void set_custom_title_bar(bool enabled);
};

} // namespace oplatform

#endif // OPLATFORM_WINDOW_HPP
