#include <omega_pbr_editor/component_editor/editors/atmosphere_editor.hpp>

#include <omega_editor/widgets/inspector.hpp>
#include <omega_editor/widgets/scalar_editor.hpp>
#include <omega_editor/widgets/vector_editor.hpp>

#include <omega_pbr/atmosphere/atmosphere.hpp>

#include <imgui.h>

#include <algorithm>
#include <cmath>
#include <limits>

namespace omega_editor
{

bool edit_atmosphere(omega::Atmosphere& atmosphere)
{
    using namespace widgets;

    bool changed = false;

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

    return changed;
}

} // namespace omega_editor
