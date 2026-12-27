#include <omega_lights_editor/component_editor/editors/point_light_editor.hpp>
#include <omega_editor/widgets/inspector.hpp>
#include <omega_editor/widgets/scalar_editor.hpp>

#include <omega_lights/lighting/point_light.hpp>

#include <imgui.h>

namespace omega_editor
{

bool edit_point_light(omega::PointLight& light)
{
    using namespace widgets;

    bool changed = false;

    if (begin_properties("LightProperties"))
    {
        property("Color");

        changed |= ImGui::ColorEdit3("##Color", &light.color.x);

        property("Intensity");

        changed |= edit_positive("##Intensity", light.intensity, 0.1f);

        property("Range");

        changed |= edit_positive("##Range", light.range, 0.1f);

        ImGui::EndTable();
    }

    return changed;
}

} // namespace omega_editor
