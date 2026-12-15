#include <omega_editor/layout/viewport_overlay_settings.hpp>

#include <omega_editor/rendering/selection_highlight_settings.hpp>

#include <omega_editor/widgets/scalar_editor.hpp>
#include <omega_editor/widgets/segmented_control.hpp>

#include <imgui.h>

namespace omega_editor
{

namespace
{

void property(const char* label)
{
    ImGui::TableNextRow();

    ImGui::TableSetColumnIndex(0);

    ImGui::AlignTextToFramePadding();

    ImGui::TextUnformatted(label);

    ImGui::TableSetColumnIndex(1);

    ImGui::SetNextItemWidth(-1.0f);
}

bool begin_properties(const char* id)
{
    constexpr ImGuiTableFlags flags = ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_NoSavedSettings;

    if (!ImGui::BeginTable(id, 2, flags))
        return false;

    ImGui::TableSetupColumn("Property", ImGuiTableColumnFlags_WidthStretch, 1.1f);

    ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch, 1.0f);

    return true;
}

void edit_pixels(const char* id, float& value, float minimum, float maximum)
{
    widgets::edit_scaled_float(id, value, 1.0f, 0.1f, minimum, maximum, "%.1f px");
}

} // namespace

void draw_viewport_overlay_settings(SelectionHighlightSettings& settings)
{
    // Header

    ImGui::AlignTextToFramePadding();

    ImGui::TextUnformatted("Viewport Overlays");

    ImGui::SameLine();

    const float reset_width = ImGui::CalcTextSize("Reset").x + ImGui::GetStyle().FramePadding.x * 2.0f;

    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x - reset_width);

    if (ImGui::SmallButton("Reset"))
    {
        settings = SelectionHighlightSettings{};
    }

    ImGui::Separator();

    ImGui::Spacing();

    // Global visibility

    ImGui::Checkbox("Selection Highlights", &settings.enabled);

    ImGui::Spacing();

    ImGui::BeginDisabled(!settings.enabled);

    // Depth mode

    ImGui::SeparatorText("Visibility");

    constexpr const char* modes[] = {"Visible", "X-Ray", "Always"};

    int depth_mode = static_cast<int>(settings.depth_mode);

    if (widgets::edit_segmented("##HighlightDepthMode", depth_mode, modes))
    {
        settings.depth_mode = static_cast<HighlightDepthMode>(depth_mode);
    }

    switch (settings.depth_mode)
    {
    case HighlightDepthMode::Visible:

        ImGui::TextDisabled("Hide occluded highlights.");

        break;

    case HighlightDepthMode::XRay:

        ImGui::TextDisabled("Distinguish occluded highlights.");

        break;

    case HighlightDepthMode::Always:

        ImGui::TextDisabled("Ignore scene depth.");

        break;
    }

    ImGui::Spacing();

    // Appearance

    ImGui::SeparatorText("Appearance");

    if (begin_properties("##HighlightAppearance"))
    {
        property("Line Thickness");

        edit_pixels("##LineThickness", settings.line_thickness, 1.0f, 8.0f);

        property("Outline Thickness");

        edit_pixels("##OutlineThickness", settings.outline_thickness, 1.0f, 8.0f);

        ImGui::EndTable();
    }

    ImGui::Spacing();

    // X-ray appearance

    ImGui::SeparatorText("Occluded Geometry");

    ImGui::BeginDisabled(settings.depth_mode != HighlightDepthMode::XRay);

    if (begin_properties("##OccludedAppearance"))
    {
        property("Opacity");

        widgets::edit_percentage("##OccludedOpacity", settings.occluded_opacity);

        property("Dashed");

        ImGui::Checkbox("##OccludedDashed", &settings.occluded_dashed);

        ImGui::BeginDisabled(!settings.occluded_dashed);

        property("Dash Length");

        edit_pixels("##DashLength", settings.dash_length, 1.0f, 64.0f);

        property("Gap Length");

        edit_pixels("##GapLength", settings.gap_length, 0.0f, 64.0f);

        ImGui::EndDisabled();

        ImGui::EndTable();
    }

    ImGui::EndDisabled();

    ImGui::EndDisabled();
}

} // namespace omega_editor