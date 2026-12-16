#ifndef OMEGA_EDITOR_SELECTION_HIGHLIGHT_SETTINGS_HPP
#define OMEGA_EDITOR_SELECTION_HIGHLIGHT_SETTINGS_HPP

#include <omega_editor/rendering/highlight_depth_mode.hpp>

namespace omega_editor
{

struct SelectionHighlightSettings
{
    // Visibility
    bool enabled = true;

    HighlightDepthMode depth_mode = HighlightDepthMode::XRay;

    // Appearance
    float line_thickness = 2.0f;
    float outline_thickness = 2.0f;

    // Occluded geometry
    float occluded_opacity = 0.35f;

    bool occluded_dashed = true;

    float dash_length = 6.0f;
    float gap_length = 4.0f;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_SELECTION_HIGHLIGHT_SETTINGS_HPP
