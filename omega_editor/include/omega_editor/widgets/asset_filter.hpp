#ifndef OMEGA_EDITOR_WIDGET_ASSET_FILTER_HPP
#define OMEGA_EDITOR_WIDGET_ASSET_FILTER_HPP

#include <omega/graphics/assets/acquisition/asset_consumer_usage.hpp>
#include <omega/graphics/assets/core/asset_info.hpp>

#include <imgui.h>

namespace omega_editor::widgets
{

enum class AssetFilter
{
    All,
    SceneRequested,
    SceneUnused,
    Referenced,
    Unreferenced,
    GpuResident,
    Failed
};

inline constexpr float asset_filter_width = 150.0f;

inline void edit_asset_filter(AssetFilter& filter, bool supports_gpu_residency = true)
{
    const char* names[] = {"All assets",   "Scene requested", "Scene unused", "Referenced",
                           "Unreferenced", "GPU resident",    "Failed"};

    ImGui::SetNextItemWidth(asset_filter_width);

    if (ImGui::BeginCombo("##AssetFilter", names[static_cast<int>(filter)]))
    {
        for (int i = 0; i < IM_ARRAYSIZE(names); ++i)
        {
            const auto candidate = static_cast<AssetFilter>(i);

            if (!supports_gpu_residency && candidate == AssetFilter::GpuResident)
            {
                continue;
            }

            const bool selected = filter == candidate;

            if (ImGui::Selectable(names[i], selected))
                filter = candidate;

            if (selected)
                ImGui::SetItemDefaultFocus();
        }

        ImGui::EndCombo();
    }
}

inline bool matches_asset_filter(AssetFilter filter, const omega::AssetInfo& info,
                                 const omega::AssetConsumerUsage& scene)
{
    switch (filter)
    {
    case AssetFilter::All:
        return true;

    case AssetFilter::SceneRequested:
        return scene.gpu.was_requested();

    case AssetFilter::SceneUnused:
        return !scene.gpu.was_requested();

    case AssetFilter::Referenced:
        return info.references != 0;

    case AssetFilter::Unreferenced:
        return info.references == 0;

    case AssetFilter::GpuResident:
        return info.gpu_resident;

    case AssetFilter::Failed:
        return info.cpu_job == omega::AssetJobState::Failed || info.gpu_job == omega::AssetJobState::Failed ||
               !info.error.empty();
    }

    return true;
}

} // namespace omega_editor::widgets

#endif // OMEGA_EDITOR_WIDGET_ASSET_FILTER_HPP
