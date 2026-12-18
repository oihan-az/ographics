#include <omega_editor/component_editor/editors/orthogonal_camera_editor.hpp>

#include <omega_editor/widgets/range_editor.hpp>

#include <omega_graphics/camera/camera.hpp>

#include <imgui.h>

namespace omega_editor
{

bool edit_orthogonal_camera(omega::OrthogonalCamera& camera)
{
    using namespace widgets;

    bool changed = false;

    auto& proj = camera.proj;

    ImGui::SeparatorText("Horizontal Bounds");

    RangeEditorOptions horizontal{};

    horizontal.first_label = "Left";
    horizontal.second_label = "Right";

    horizontal.minimum_gap = 0.001f;

    changed |= edit_range("##HorizontalBounds", proj.left, proj.right, horizontal);

    ImGui::SeparatorText("Vertical Bounds");

    RangeEditorOptions vertical{};

    vertical.first_label = "Bottom";
    vertical.second_label = "Top";

    vertical.minimum_gap = 0.001f;

    changed |= edit_range("##VerticalBounds", proj.bottom, proj.top, vertical);

    ImGui::SeparatorText("Clipping");

    RangeEditorOptions clipping{};

    clipping.first_label = "Near";
    clipping.second_label = "Far";

    clipping.first_speed = 0.01f;
    clipping.second_speed = 1.0f;

    clipping.minimum_gap = 0.001f;

    changed |= edit_range("##ClippingPlanes", proj.near_plane, proj.far_plane, clipping);

    return changed;
}

} // namespace omega_editor
