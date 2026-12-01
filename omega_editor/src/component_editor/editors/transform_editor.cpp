#include <omega_editor/component_editor/editors/transform_editor.hpp>

#include <omega/core/math/angle.hpp>
#include <omega/core/math/quaternion.hpp>
#include <omega/transform/transform.hpp>

#include <imgui.h>

namespace omega_editor
{

bool edit_transform(omega::Transform& transform)
{
    bool changed = false;

    changed |= ImGui::DragFloat3("Position", &transform.position.x, 0.1f);

    omega::Vector3 rotation = omega::degrees(omega::euler_angles(transform.rotation));

    if (ImGui::DragFloat3("Rotation", &rotation.x, 0.1f))
    {
        transform.rotation = glm::quat(omega::radians(rotation));
        changed = true;
    }

    static bool uniform_scale = true;

    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted("Scale");
    ImGui::SameLine();

    const float button_size = ImGui::GetFrameHeight();

    if (ImGui::Button(uniform_scale ? "U" : "D", ImVec2(button_size, button_size)))
    {
        uniform_scale = !uniform_scale;

        if (uniform_scale)
        {
            transform.scale.z = transform.scale.y = transform.scale.x;
            changed = true;
        }
    }

    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("Uniform Scale");

    ImGui::SameLine();

    if (uniform_scale)
    {
        float scale = transform.scale.x;

        if (ImGui::DragFloat("##Scale", &scale, 0.1f))
        {
            transform.scale = omega::Vector3(scale);
            changed = true;
        }
    }
    else
    {
        changed |= ImGui::DragFloat3("##Scale", &transform.scale.x, 0.1f);
    }

    return changed;
}

} // namespace omega_editor