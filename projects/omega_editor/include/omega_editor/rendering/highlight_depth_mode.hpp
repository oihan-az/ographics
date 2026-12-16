#ifndef OMEGA_EDITOR_HIGHLIGHT_DEPTH_MODE_HPP
#define OMEGA_EDITOR_HIGHLIGHT_DEPTH_MODE_HPP

#include <cstdint>

namespace omega_editor
{

enum class HighlightDepthMode : uint32_t
{
    Visible = 0,
    XRay = 1,
    Always = 2
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_HIGHLIGHT_DEPTH_MODE_HPP
