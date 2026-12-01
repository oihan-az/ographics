#include <omega_editor/component_editor/editors/shadow_editor.hpp>
#include <omega_editor/component_editor/editors/directional_shadow_editor.hpp>

#include <omega/shadows/directional_shadow.hpp>

#include <imgui.h>

#include <algorithm>
#include <cmath>

namespace
{

bool edit_shadow_cascades(omega::ShadowCascadeSettings& cascades, float shadow_base_resolution)
{
    bool changed = false;

    if (!ImGui::CollapsingHeader("Cascades", ImGuiTreeNodeFlags_DefaultOpen))
        return false;

    // Cascade count
    uint32_t count = cascades.count;

    if (ImGui::InputScalar("Cascade Count", ImGuiDataType_U32, &count))
    {
        count = std::max(count, 1u);

        if (count != cascades.count)
        {
            cascades.count = count;

            // Regenerate manual splits when topology changes
            // These are initial values; the user can edit them
            cascades.manual_splits.resize(count - 1);

            const float distance = cascades.max_shadow_distance;

            for (uint32_t i = 1; i < count; ++i)
            {
                cascades.manual_splits[i - 1] = distance * (static_cast<float>(i) / static_cast<float>(count));
            }

            changed = true;
        }
    }

    // Resolution multiplier
    changed |= ImGui::SliderFloat("Resolution Scale", &cascades.resolution_scale, 0.01f, 1.0f, "%.2f");

    ImGui::SetItemTooltip("Resolution of cascade i = base resolution * scale^i.\n"
                          "1.0 keeps all cascades at the same resolution.");

    if (ImGui::TreeNode("Cascade Resolutions"))
    {
        const double base_resolution = static_cast<double>(shadow_base_resolution);
        for (uint32_t i = 0; i < count; ++i)
        {
            const double scaled = base_resolution * std::pow(static_cast<double>(cascades.resolution_scale), static_cast<double>(i));

            const uint32_t resolution = static_cast<uint32_t>(std::clamp(std::floor(scaled + 0.5), 1.0, base_resolution));
            ImGui::Text("Cascade %u: %u x %u", i, resolution, resolution);
        }

        ImGui::TreePop();
    }

    // Maximum shadow distance
    changed |= ImGui::DragFloat("Max Shadow Distance", &cascades.max_shadow_distance, 1.0f, 0.01f, 10000.0f, "%.2f");

    ImGui::SetItemTooltip("Maximum camera-space distance receiving directional shadows.\n"
                          "The effective distance is limited by the camera far plane.");

    // Maximum occluder distance
    changed |= ImGui::DragFloat("Max Occluder Distance", &cascades.max_occluder_distance, 1.0f, 0.0f, 10000.0f, "%.2f");

    ImGui::SetItemTooltip("Extends each cascade's light-space near plane toward\n"
                          "potential shadow casters outside the visible camera slice.");

    ImGui::Separator();

    // Split mode
    constexpr const char* split_modes[] = {"Practical", "Manual"};

    int split_mode = static_cast<int>(cascades.split_mode);

    if (ImGui::Combo("Split Mode", &split_mode, split_modes, IM_ARRAYSIZE(split_modes)))
    {
        cascades.split_mode = static_cast<omega::CascadeSplitMode>(split_mode);

        if (cascades.split_mode == omega::CascadeSplitMode::Manual &&
            cascades.manual_splits.size() != cascades.count - 1)
        {
            cascades.manual_splits.resize(cascades.count - 1);

            for (uint32_t i = 1; i < cascades.count; ++i)
            {
                cascades.manual_splits[i - 1] = cascades.max_shadow_distance * (static_cast<float>(i) / static_cast<float>(cascades.count));
            }
        }

        changed = true;
    }

    if (cascades.split_mode == omega::CascadeSplitMode::Practical)
    {
        changed |= ImGui::SliderFloat("Split Lambda", &cascades.split_lambda, 0.0f, 1.0f, "%.2f");

        ImGui::SetItemTooltip("0.0 = linear splits.\n"
                              "1.0 = logarithmic splits.\n"
                              "0.5 = equal combination.");
    }
    else
    {
        ImGui::TextDisabled("Split distances are measured along camera depth.");

        if (cascades.manual_splits.size() != cascades.count - 1)
        {
            ImGui::TextDisabled("Manual split count does not match cascade count.");
        }
        else
        {
            for (uint32_t i = 0; i < cascades.manual_splits.size(); ++i)
            {
                ImGui::PushID(static_cast<int>(i));

                const float minimum = i == 0 ? 0.0f : cascades.manual_splits[i - 1];
                const float maximum = i + 1 < cascades.manual_splits.size() ? cascades.manual_splits[i + 1]
                                                                            : cascades.max_shadow_distance;

                float split = cascades.manual_splits[i];

                if (ImGui::DragFloat("Split Distance", &split, 0.25f, 0.0f, cascades.max_shadow_distance, "%.2f"))
                {
                    // Preserve strictly increasing split distances
                    // Leave a small separation from adjacent splits
                    constexpr float epsilon = 0.001f;

                    const float lower = minimum + epsilon;
                    const float upper = maximum - epsilon;

                    if (lower < upper)
                    {
                        split = std::clamp(split, lower, upper);

                        if (split != cascades.manual_splits[i])
                        {
                            cascades.manual_splits[i] = split;
                            changed = true;
                        }
                    }
                }

                ImGui::PopID();
            }
        }

        ImGui::TextDisabled("Manual splits must also lie before the camera's\n"
                            "effective shadow far distance.");
    }

    ImGui::Separator();

    // Cascade blending
    changed |= ImGui::SliderFloat("Blend Fraction", &cascades.blend_fraction, 0.0f, 1.0f, "%.2f");

    ImGui::SetItemTooltip("Extends each cascade into the following cascade.\n"
                          "0.0 = no overlap.\n"
                          "1.0 = extend to the following cascade's far split.\n"
                          "Shadow visibility is linearly blended in the overlap.");

    return changed;
}

} // namespace

namespace omega_editor
{

bool edit_directional_shadow(omega::DirectionalShadow& shadow)
{
    bool changed = edit_shadow(shadow, 256, 4096);
    changed |= edit_shadow_cascades(shadow.cascades, shadow.map.resolution);

    return changed;
}

} // namespace omega_editor