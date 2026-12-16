#ifndef OMEGA_EDITOR_WIDGET_ASSET_STATUS_HPP
#define OMEGA_EDITOR_WIDGET_ASSET_STATUS_HPP

#include <omega/graphics/assets/core/asset_info.hpp>
#include <omega_editor/widgets/inspector.hpp>
#include <omega_editor/ui/semantic_colors.hpp>
#include <omega/graphics/assets/acquisition/asset_consumer_usage.hpp>
#include <omega/graphics/assets/upload/asset_streaming_info.hpp>

#include <imgui.h>

#include <optional>
#include <string>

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
        return semantic_colors::success;

    switch (info.gpu_job)
    {
    case omega::AssetJobState::Failed:
        return semantic_colors::error;

    case omega::AssetJobState::Uploading:
        return semantic_colors::information;

    case omega::AssetJobState::Queued:
        return semantic_colors::pending;

    default:
        return ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled);
    }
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
        return semantic_colors::success;

    if (stats.usable != 0)
        return semantic_colors::information;

    return semantic_colors::pending;
}

inline std::string gpu_asset_status(const omega::AssetInfo& info,
                                    const std::optional<omega::AssetStreamingInfo>& streaming)
{
    if (!streaming)
        return gpu_asset_state(info);

    const auto& s = *streaming;

    if (info.gpu_job == omega::AssetJobState::Failed)
        return "Failed";

    if (s.resident)
        return "Resident";

    if (s.has_destination)
    {
        if (s.remaining_bytes() == 0)
            return "Finalizing";

        if (s.submitted_bytes != 0)
        {
            return "Uploading (" + std::to_string(static_cast<int>(s.progress() * 100.0f)) + "%)";
        }

        if (s.ready_bytes != 0)
            return "Ready to upload";

        if (s.read_ahead_bytes != 0)
            return "Reading";

        return "Allocated";
    }

    return gpu_asset_state(info);
}

} // namespace omega_editor::widgets

#endif // OMEGA_EDITOR_WIDGET_ASSET_STATUS_HPP
