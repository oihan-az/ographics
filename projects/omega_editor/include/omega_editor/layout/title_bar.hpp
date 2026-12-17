#ifndef OMEGA_EDITOR_TITLE_BAR_HPP
#define OMEGA_EDITOR_TITLE_BAR_HPP

namespace oplatform
{

class Window;

} // namespace oplatform

namespace omega_editor
{

class ScopedTitleBar
{
  public:
    ScopedTitleBar();
    ~ScopedTitleBar();

    ScopedTitleBar(const ScopedTitleBar&) = delete;
    ScopedTitleBar& operator=(const ScopedTitleBar&) = delete;

    [[nodiscard]] bool is_open() const { return m_open; }

  private:
    bool m_open = false;
};

class TitleBar
{
  public:
    float render(oplatform::Window& window, const char* title, bool maximizable = true) const;
    void render_branding(const char* title) const;
    void render_window_controls(oplatform::Window& window, bool maximizable = true) const;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_TITLE_BAR_HPP
