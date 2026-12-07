#pragma once

#include <omega/shadows/shadow_filter.hpp>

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

            const std::string preview =
                std::to_string(shadow.map.resolution) + " x " + std::to_string(shadow.map.resolution);

            if (ImGui::BeginCombo("##Resolution", preview.c_str()))
            {
                for (uint32_t resolution = min_resolution;; resolution *= 2u)
                {
                    const bool selected = shadow.map.resolution == resolution;
                    const std::string label = std::to_string(resolution) + " x " + std::to_string(resolution);

                    if (ImGui::Selectable(label.c_str(), selected) && !selected)
                    {
                        shadow.map.resolution = resolution;
                        changed = true;
                    }

                    if (selected)
                        ImGui::SetItemDefaultFocus();

                    if (resolution >= max_resolution)
                        break;
                }

                ImGui::EndCombo();
            }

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
                changed |= ImGui::DragFloat("##NearPlane", &shadow.near_plane, 0.001f, 0.001f, 100.0f, "%.4f",
                                            ImGuiSliderFlags_AlwaysClamp);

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
            changed |= ImGui::DragFloat("##DepthBias", &shadow.compare.depth_bias, 0.00001f, 0.0f, 0.1f, "%.6f",
                                        ImGuiSliderFlags_AlwaysClamp);

            ImGui::SetItemTooltip("Offsets the depth comparison to reduce shadow self-intersection. "
                                  "Excessive bias can cause shadows to detach from their casters.");

            property("Normal Bias");
            changed |= ImGui::DragFloat("##NormalBias", &shadow.compare.normal_bias, 0.001f, 0.0f, 1.0f, "%.4f",
                                        ImGuiSliderFlags_AlwaysClamp);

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

            if (ImGui::Combo("##FilterMode", &mode, modes, IM_ARRAYSIZE(modes)))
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

                int filter_samples = static_cast<int>(filter.filter_samples);

                if (ImGui::SliderInt("##FilterSamples", &filter_samples, 1, 64, "%d", ImGuiSliderFlags_AlwaysClamp))
                {
                    filter.filter_samples = static_cast<uint32_t>(filter_samples);
                    changed = true;
                }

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

                int blocker_samples = static_cast<int>(filter.blocker_samples);

                if (ImGui::SliderInt("##BlockerSamples", &blocker_samples, 1, 64, "%d", ImGuiSliderFlags_AlwaysClamp))
                {
                    filter.blocker_samples = static_cast<uint32_t>(blocker_samples);
                    changed = true;
                }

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