#include <omega_editor/layout/viewport_snap_settings.hpp>

#include <omega_editor/gizmos/transform_gizmo.hpp>
#include <omega_editor/widgets/icon_button.hpp>
#include <omega_editor/widgets/scalar_editor.hpp>

#include <imgui.h>

namespace omega_editor
{

namespace
{

bool snap_property(const char* label, const char* id, float& value, float speed, float minimum, float maximum,
                   const char* format, const char* tooltip)
{
    ImGui::TableNextRow();

    ImGui::TableSetColumnIndex(0);

    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(label);

    ImGui::TableSetColumnIndex(1);

    ImGui::SetNextItemWidth(-1.0f);

    const bool changed = widgets::edit_scaled_float(id, value, 1.0f, speed, minimum, maximum, format);

    ImGui::SetItemTooltip("%s", tooltip);

    return changed;
}

} // namespace

void draw_viewport_snap_settings(TransformGizmo& gizmo)
{
    // Header

    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted("Snapping");

    if (widgets::reset_button_right("##ResetSnapSettings", "Restore default snapping increments"))
    {
        gizmo.reset_snap_settings();
    }

    ImGui::Separator();
    ImGui::Spacing();

    // Global snapping state

    bool enabled = gizmo.snapping_enabled();

    if (ImGui::Checkbox("Enable Snapping", &enabled))
    {
        gizmo.set_snapping_enabled(enabled);
    }

    ImGui::Spacing();

    // Snapping increments

    ImGui::SeparatorText("Increments");

    constexpr ImGuiTableFlags flags = ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_NoSavedSettings;

    if (ImGui::BeginTable("##SnapProperties", 2, flags))
    {
        ImGui::TableSetupColumn("Property", ImGuiTableColumnFlags_WidthStretch, 1.0f);

        ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch, 1.2f);

        float translation = gizmo.translation_snap();

        if (snap_property("Translate", "##Translation", translation, 0.01f, 0.001f, 100.0f, "%.3f",
                          "Translation increment in world units."))
        {
            gizmo.set_translation_snap(translation);
        }

        float rotation = gizmo.rotation_snap();

        if (snap_property("Rotate", "##Rotation", rotation, 0.5f, 0.1f, 180.0f, "%.1f deg",
                          "Rotation increment in degrees."))
        {
            gizmo.set_rotation_snap(rotation);
        }

        float scale = gizmo.scale_snap();

        if (snap_property("Scale", "##Scale", scale, 0.01f, 0.001f, 10.0f, "%.3f", "Scale increment."))
        {
            gizmo.set_scale_snap(scale);
        }

        ImGui::EndTable();
    }

    ImGui::Spacing();

    ImGui::TextDisabled("Drag or Ctrl+Click to edit.");
}

} // namespace omega_editor