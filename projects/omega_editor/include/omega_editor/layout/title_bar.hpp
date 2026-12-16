#ifndef OMEGA_EDITOR_TITLE_BAR_HPP
#define OMEGA_EDITOR_TITLE_BAR_HPP

namespace oplatform
{

class Window;

} // namespace oplatform

namespace omega_editor
{

class TitleBar
{
  public:
    void render_window_controls(oplatform::Window& window) const;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_TITLE_BAR_HPP
