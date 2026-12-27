#ifndef OMEGA_EDITOR_COMMON_SHADOW_EDITOR_TPP
#define OMEGA_EDITOR_COMMON_SHADOW_EDITOR_TPP

#include <omega_editor/widgets/integer_editor.hpp>
#include <omega_editor/widgets/resolution_editor.hpp>
#include <omega_editor/widgets/scalar_editor.hpp>
#include <omega_editor/widgets/segmented_control.hpp>

#include <omega_shadows/shadows/shadow_filter.hpp>

#include <omega_editor/widgets/inspector.hpp>

#include <imgui.h>

#include <algorithm>
#include <bit>
#include <cstdint>
#include <string>

namespace omega_editor
{

template <typename TShadow> bool edit_shadow(TShadow& shadow, uint32_t min_resolution, uint32_t max_resolution)
{
    using namespace widgets;

    bool changed = false;

    // Shadow map
    if (ImGui::TreeNodeEx("Shadow Map", section_flags | ImGuiTreeNodeFlags_DefaultOpen))
    {
        min_resolution = std::max(1u, std::bit_floor(min_resolution));
        max_resolution = std::max(min_resolution, std::bit_floor(max_resolution));

        const uint32_t resolution = std::clamp(std::bit_floor(shadow.map.resolution), min_resolution, max_resolution);

        if (shadow.map.resolution != resolution)
        {
            shadow.map.resolution = resolution;
            changed = true;
        }

        if (begin_properties("ShadowMapProperties"))
        {
            property("Resolution");

            changed |= edit_resolution("##Resolution", shadow.map.resolution, min_resolution, max_resolution);

            ImGui::SetItemTooltip("Base shadow map resolution. Higher resolutions improve spatial detail "
                                  "but increase shadow rendering cost and atlas usage.");

            ImGui::EndTable();
        }

        ImGui::TreePop();
    }

    ImGui::Spacing();

    // Shadow projection
    if constexpr (requires { shadow.near_plane; })
    {
        if (ImGui::TreeNodeEx("Shadow Projection", section_flags | ImGuiTreeNodeFlags_DefaultOpen))
        {
            if (begin_properties("ShadowProjectionProperties"))
            {
                property("Near Plane");
                changed |= edit_log_float("##NearPlane", shadow.near_plane, 0.001f, 100.0f, "%.4f");

                ImGui::SetItemTooltip("Near clipping distance of the shadow projection. "
                                      "Increasing this value improves perspective depth precision "
                                      "but excludes shadow casters close to the light source.");

                ImGui::EndTable();
            }

            ImGui::TreePop();
        }

        ImGui::Spacing();
    }

    // Shadow comparison
    if (ImGui::TreeNodeEx("Shadow Comparison", section_flags | ImGuiTreeNodeFlags_DefaultOpen))
    {
        if (begin_properties("ShadowComparisonProperties"))
        {
            property("Depth Bias");
            changed |= edit_log_float("##DepthBias", shadow.compare.depth_bias, 0.0f, 0.1f, "%.6f");

            ImGui::SetItemTooltip("Offsets the depth comparison to reduce shadow self-intersection. "
                                  "Excessive bias can cause shadows to detach from their casters.");

            property("Normal Bias");
            changed |= edit_log_float("##NormalBias", shadow.compare.normal_bias, 0.0f, 1.0f, "%.4f");

            ImGui::SetItemTooltip(
                "Offsets the receiving surface along its normal before evaluating shadow visibility.");

            ImGui::EndTable();
        }

        ImGui::TreePop();
    }

    ImGui::Spacing();

    // Shadow filtering
    if (ImGui::TreeNodeEx("Shadow Filtering", section_flags | ImGuiTreeNodeFlags_DefaultOpen))
    {
        auto& filter = shadow.filter;

        if (begin_properties("ShadowFilterProperties"))
        {
            property("Filter Mode");

            constexpr const char* modes[] = {"Hard", "PCF", "PCSS"};
            int mode = static_cast<int>(filter.mode);

            if (edit_segmented("##FilterMode", mode, modes))
            {
                filter.mode = static_cast<omega::ShadowFilterMode>(mode);
                changed = true;
            }

            ImGui::SetItemTooltip("Hard: Single shadow comparison.\n"
                                  "PCF: Percentage-closer filtering.\n"
                                  "PCSS: Percentage-closer soft shadows with variable penumbra size.");

            ImGui::EndTable();
        }

        // Percentage-closer filtering
        if (filter.mode == omega::ShadowFilterMode::PCF || filter.mode == omega::ShadowFilterMode::PCSS)
        {
            ImGui::Spacing();
            ImGui::SeparatorText("Visibility Filtering");

            if (begin_properties("VisibilityFilterProperties"))
            {
                property("Filter Radius");
                changed |= ImGui::DragFloat("##FilterRadius", &filter.radius, 0.1f, 0.0f, 32.0f, "%.2f texels",
                                            ImGuiSliderFlags_AlwaysClamp);

                ImGui::SetItemTooltip(
                    "Base sampling radius of the shadow visibility filter, measured in shadow texels.");

                property("Filter Samples");

                changed |= edit_count("##FilterSamples", filter.filter_samples, 1u, 64u);

                ImGui::SetItemTooltip("Number of shadow visibility samples. Higher sample counts improve "
                                      "filtering quality at increased GPU cost.");

                ImGui::EndTable();
            }
        }

        // Percentage-closer soft shadows
        if (filter.mode == omega::ShadowFilterMode::PCSS)
        {
            ImGui::Spacing();
            ImGui::SeparatorText("Penumbra");

            if (begin_properties("PenumbraProperties"))
            {
                property("Light Size");
                changed |= ImGui::DragFloat("##LightSize", &filter.light_size, 0.005f, 0.0f, 10.0f, "%.4f",
                                            ImGuiSliderFlags_AlwaysClamp);

                ImGui::SetItemTooltip("Effective light source size used to estimate penumbra width. "
                                      "Directional lights use an angular size in radians; "
                                      "punctual lights use a world-space size.");

                property("Maximum Radius");
                changed |= ImGui::DragFloat("##MaxFilterRadius", &filter.max_radius, 0.25f, filter.radius, 64.0f,
                                            "%.2f texels", ImGuiSliderFlags_AlwaysClamp);

                ImGui::SetItemTooltip("Maximum visibility filtering radius. Limits the estimated penumbra "
                                      "size in shadow texels.");

                ImGui::EndTable();
            }

            ImGui::Spacing();
            ImGui::SeparatorText("Blocker Search");

            if (begin_properties("BlockerSearchProperties"))
            {
                property("Blocker Samples");

                changed |= edit_count("##BlockerSamples", filter.blocker_samples, 1u, 64u);

                ImGui::SetItemTooltip("Number of depth samples used to estimate the average blocker depth. "
                                      "This estimate determines the penumbra size.");

                ImGui::EndTable();
            }

            if (filter.max_radius < filter.radius)
            {
                filter.max_radius = filter.radius;
                changed = true;
            }
        }

        ImGui::TreePop();
    }

    return changed;
}

} // namespace omega_editor

#endif // OMEGA_EDITOR_COMMON_SHADOW_EDITOR_TPP
