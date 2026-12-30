#include <omega_atmosphere_editor/render_feature_editor/editors/atmosphere_editor.hpp>

#include <omega_editor/icons/icons.hpp>
#include <omega_editor/widgets/inspector.hpp>
#include <omega_editor/widgets/scalar_editor.hpp>
#include <omega_editor/widgets/vector_editor.hpp>

#include <omega_atmosphere/features/environment/environment_map_gen.hpp>
#include <omega_lights/lighting/directional_light.hpp>
#include <omega_scene/scene/scene.hpp>
#include <omega_scene/name/entity_name.hpp>
#include <omega_ecs/component/component_system.hpp>

#include <imgui.h>

#include <algorithm>
#include <cmath>
#include <limits>

namespace omega_editor
{

bool edit_atmosphere(omega::EnvironmentMapGen& feature)
{
    using namespace widgets;

    auto atmosphere = feature.settings();
    bool changed = false;
    const auto* scene = feature.scene();
    const auto& components = feature.components();
    const auto sun = feature.sun();
    const auto label = [&](omega::Entity entity)
    {
        return omega::entity_display_name(entity, components) + " [" + std::to_string(entity.index) + "]";
    };
    const bool automatic = atmosphere.sun_id.empty();
    std::string preview = automatic ? "Automatic" : "Missing directional light";
    if (sun.is_valid())
        preview = automatic ? "Automatic - " + label(sun) : label(sun);
    if (ImGui::BeginCombo("Directional Light", preview.c_str()))
    {
        if (ImGui::Selectable("Automatic", automatic) && !automatic)
        {
            atmosphere.sun_id.clear();
            changed = true;
        }
        if (scene)
        {
            for (const auto entity : components.entities_with<omega::DirectionalLight>())
            {
                const auto it = scene->entities().find(entity);
                if (it == scene->entities().end())
                    continue;
                ImGui::PushID(it->second.c_str());
                if (ImGui::Selectable(label(entity).c_str(), it->second == atmosphere.sun_id))
                {
                    atmosphere.sun_id = it->second;
                    changed = true;
                }
                ImGui::PopID();
            }
        }
        ImGui::EndCombo();
    }
    if (atmosphere.enabled && !sun.is_valid())
        ImGui::TextWrapped("No matching directional light in this scene. The environment is cleared.");

    ImGui::SeparatorText("IBL Environment Map");
    const auto face_size = std::to_string(atmosphere.cubemap_resolution) + " px";
    const float warning_size = ImGui::GetTextLineHeight();
    const float spacing = ImGui::GetStyle().ItemInnerSpacing.x;
    const float field_width = ImGui::CalcItemWidth();
    ImGui::Dummy(ImVec2(warning_size, ImGui::GetFrameHeight()));
    if (ImGui::IsItemVisible())
    {
        auto position = ImGui::GetItemRectMin();
        position.y += (ImGui::GetFrameHeight() - warning_size) * 0.5f;
        icons::draw_warning(ImGui::GetWindowDrawList(), position, warning_size, IM_COL32(216, 175, 104, 255));
    }
    ImGui::SetItemTooltip("Changing resolution rebuilds the pipeline and clears render feature undo history.\n"
                          "Resolution affects lighting only. The visible sky renders at the viewport resolution.");
    ImGui::SameLine(0.0f, spacing);
    ImGui::SetNextItemWidth(std::max(ImGui::GetFrameHeight(), field_width - warning_size - spacing));
    if (ImGui::BeginCombo("Cubemap Resolution", face_size.c_str()))
    {
        for (int size : omega::AtmosphereSettings::cubemap_resolutions)
        {
            const bool selected = size == atmosphere.cubemap_resolution;
            const auto option = std::to_string(size) + " px";
            if (ImGui::Selectable(option.c_str(), selected) && !selected)
            {
                atmosphere.cubemap_resolution = size;
                changed = true;
            }
            if (selected)
                ImGui::SetItemDefaultFocus();
        }
        ImGui::EndCombo();
    }
    if (feature.settings().cubemap_resolution != feature.active_resolution())
    {
        ImGui::Text("Active resolution: %d px", feature.active_resolution());
        if (ImGui::Button("Retry pipeline rebuild"))
            feature.set_settings(atmosphere);
    }

    ImGui::SeparatorText("Integration");
    changed |= ImGui::SliderInt("View Samples", &atmosphere.view_samples, 1, 64, "%d", ImGuiSliderFlags_AlwaysClamp);
    changed |= ImGui::SliderInt("Sun Samples", &atmosphere.sun_samples, 1, 32, "%d", ImGuiSliderFlags_AlwaysClamp);
    ImGui::SetItemTooltip("Sun samples are evaluated at every view sample.");

    constexpr float meters_to_kilometers = 0.001f;
    constexpr float coefficient_scale = 1.0e6f;

    constexpr float max_float = std::numeric_limits<float>::max();

    constexpr float max_radius = max_float * 0.25f;

    // Planet geometry
    ImGui::SeparatorText("Planet Geometry");

    if (begin_properties("PlanetProperties"))
    {
        float thickness = std::max(1.0f, atmosphere.atmosphere_radius - atmosphere.planet_radius);

        bool geometry_changed = false;

        property("Planet Radius");

        geometry_changed |= edit_scaled_float("##PlanetRadius", atmosphere.planet_radius, meters_to_kilometers, 1.0f,
                                              1.0f, max_radius, "%.3f km");

        property("Atmosphere Thickness");

        geometry_changed |=
            edit_scaled_float("##Thickness", thickness, meters_to_kilometers, 0.1f, 1.0f, max_radius, "%.3f km");

        if (geometry_changed || atmosphere.atmosphere_radius <= atmosphere.planet_radius)
        {
            atmosphere.atmosphere_radius =
                std::max(atmosphere.planet_radius + thickness,
                         std::nextafter(atmosphere.planet_radius, std::numeric_limits<float>::infinity()));

            changed = true;
        }

        property("Outer Radius");

        ImGui::TextDisabled("%.3f km", atmosphere.atmosphere_radius * meters_to_kilometers);

        property("Ground Offset");

        changed |= edit_positive("##GroundOffset", atmosphere.ground_offset, 0.1f, 0.0f, "%.2f m");

        ImGui::EndTable();
    }

    // Atmospheric density
    ImGui::SeparatorText("Density");

    if (begin_properties("DensityProperties"))
    {
        property("Rayleigh Scale Height");

        changed |= edit_scaled_float("##RayleighHeight", atmosphere.rayleigh_scale_height, meters_to_kilometers, 0.01f,
                                     1.0f, max_float, "%.3f km");

        property("Mie Scale Height");

        changed |= edit_scaled_float("##MieHeight", atmosphere.mie_scale_height, meters_to_kilometers, 0.01f, 1.0f,
                                     max_float, "%.3f km");

        ImGui::EndTable();
    }

    // Scattering coefficients
    ImGui::SeparatorText("Scattering");

    VectorEditorOptions scattering_options{};

    scattering_options.speed = 0.1f;
    scattering_options.min_value = 0.0f;
    scattering_options.max_value = max_float;

    scattering_options.format = "%.3f";
    scattering_options.flags = ImGuiSliderFlags_AlwaysClamp;

    scattering_options.component_labels = {"R", "G", "B", "A"};

    auto scattering = atmosphere.rayleigh_scattering * coefficient_scale;

    if (edit_vec3("Rayleigh Scattering (1e-6 / m)", scattering, scattering_options))
    {
        atmosphere.rayleigh_scattering = scattering / coefficient_scale;

        changed = true;
    }

    if (begin_properties("ScatteringProperties"))
    {
        property("Mie Scattering");

        changed |= edit_scaled_float("##MieScattering", atmosphere.mie_scattering, coefficient_scale, 0.1f, 0.0f,
                                     max_float, "%.3f");

        ImGui::SetItemTooltip("Scattering coefficient in 1e-6 / m.");

        property("Mie Anisotropy");

        changed |= edit_factor("##Anisotropy", atmosphere.mie_anisotropy, -0.99f, 0.99f, "Backward", "Forward");

        ImGui::EndTable();
    }

    if (changed)
        feature.set_settings(atmosphere);
    return changed;
}

} // namespace omega_editor
