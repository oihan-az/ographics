#include <omega_editor/component_editor/editors/perspective_camera_editor.hpp>

#include <omega_editor/widgets/angle_editor.hpp>
#include <omega_editor/widgets/aspect_ratio_editor.hpp>
#include <omega_editor/widgets/inspector.hpp>
#include <omega_editor/widgets/range_editor.hpp>

#include <omega_graphics/camera/camera.hpp>

#include <imgui.h>

namespace omega_editor
{

bool edit_perspective_camera(omega::PerspectiveCamera& camera)
{
    using namespace widgets;

    bool changed = false;

    auto& proj = camera.proj;

    ImGui::SeparatorText("Projection");

    if (begin_properties("ProjectionProperties"))
    {
        property("Field of View");

        changed |= edit_field_of_view("##FieldOfView", proj.field_of_view);

        property("Aspect Ratio");

        changed |= edit_aspect_ratio("##AspectRatio", proj.aspect_ratio);

        ImGui::EndTable();
    }

    ImGui::SeparatorText("Clipping");

    RangeEditorOptions clipping{};

    clipping.minimum = 0.001f;
    clipping.minimum_gap = 0.001f;

    clipping.first_label = "Near";
    clipping.second_label = "Far";

    clipping.first_speed = 0.01f;
    clipping.second_speed = 1.0f;

    changed |= edit_range("##ClippingPlanes", proj.near_plane, proj.far_plane, clipping);

    return changed;
}

} // namespace omega_editor
