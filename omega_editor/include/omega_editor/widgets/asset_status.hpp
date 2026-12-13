#ifndef OMEGA_EDITOR_WIDGET_ASSET_STATUS_HPP
#define OMEGA_EDITOR_WIDGET_ASSET_STATUS_HPP

#include <omega/graphics/assets/core/asset_info.hpp>
#include <omega_editor/widgets/inspector.hpp>
#include <omega/graphics/assets/acquisition/asset_consumer_usage.hpp>
#include <imgui.h>

namespace omega_editor::widgets
{

inline const char* gpu_asset_state(const omega::AssetInfo& info)
{
    if (info.gpu_resident)
        return "Resident";
    switch (info.gpu_job)
    {
    case omega::AssetJobState::Failed:
        return "Failed";
    case omega::AssetJobState::Uploading:
        return "Uploading";
    case omega::AssetJobState::Queued:
        return "Pending";
    default:
        return "Non-resident";
    }
}
inline ImVec4 gpu_asset_color(const omega::AssetInfo& info)
{
    if (info.gpu_resident)
        return status_valid_color;

    if (info.gpu_job != omega::AssetJobState::Idle)
        return ImGui::GetStyleColorVec4(ImGuiCol_PlotHistogram);

    return ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled);
}

inline const char* cpu_asset_state(const omega::AssetInfo& info)
{
    if (info.cpu_resident)
        return "Resident";

    switch (info.cpu_job)
    {
    case omega::AssetJobState::Queued:
        return "Queued";
    case omega::AssetJobState::Loading:
        return "Loading";
    case omega::AssetJobState::Failed:
        return "Failed";
    default:
        return "Unloaded";
    }
}

inline const char* acquisition_state(const omega::AssetAcquisitionStats& stats)
{
    if (!stats.was_requested())
        return "Not requested";

    if (stats.fully_ready())
        return "Ready";

    if (stats.usable != 0)
        return "Partial";

    return "Unavailable";
}

inline ImVec4 acquisition_color(const omega::AssetAcquisitionStats& stats)
{
    if (!stats.was_requested())
    {
        return ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled);
    }

    if (stats.fully_ready())
        return status_valid_color;

    return ImGui::GetStyleColorVec4(ImGuiCol_PlotHistogram);
}

} // namespace omega_editor::widgets

#endif OMEGA_EDITOR_WIDGET_ASSET_STATUS_HPP
