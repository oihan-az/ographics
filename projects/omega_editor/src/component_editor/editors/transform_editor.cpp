#include <omega_editor/component_editor/editors/transform_editor.hpp>
#include <omega_editor/widgets/vector_editor.hpp>

#include <omega/core/math/angle.hpp>
#include <omega/core/math/quaternion.hpp>
#include <omega_scene/transform/transform.hpp>

#include <imgui.h>

namespace omega_editor
{

bool edit_transform(omega::Transform& transform, bool* active)
{
    bool changed = false;

    // Position
    widgets::VectorEditorOptions position_options{};

    position_options.active = active;
    position_options.speed = 0.1f;
    position_options.format = "%.3f";
    position_options.reset_values = std::array<float, 4>{0.0f, 0.0f, 0.0f, 0.0f};

    changed |= widgets::edit_vec3("Position", transform.position, position_options);

    // Rotation
    widgets::VectorEditorOptions rotation_options{};

    rotation_options.active = active;
    rotation_options.speed = 0.1f;
    rotation_options.format = "%.3f";
    rotation_options.reset_values = std::array<float, 4>{0.0f, 0.0f, 0.0f, 0.0f};

    omega::Vector3 rotation = omega::degrees(omega::euler_angles(transform.rotation));

    if (widgets::edit_vec3("Rotation (deg)", rotation, rotation_options))
    {
        transform.rotation = glm::quat(omega::radians(rotation));
        changed = true;
    }

    // Scale
    widgets::VectorEditorOptions scale_options{};

    scale_options.active = active;
    scale_options.speed = 0.1f;
    scale_options.format = "%.3f";
    scale_options.reset_values = std::array<float, 4>{1.0f, 1.0f, 1.0f, 1.0f};

    static bool uniform_scale = true;

    ImGui::PushID("Scale");

    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted("Scale");
    ImGui::SameLine();

    const float button_size = ImGui::GetFrameHeight();

    if (ImGui::Button(uniform_scale ? "U###Uniform" : "D###Uniform", ImVec2(button_size, button_size)))
    {
        uniform_scale = !uniform_scale;

        if (uniform_scale)
        {
            transform.scale = omega::Vector3(transform.scale.x);
            changed = true;
        }
    }

    if (ImGui::IsItemHovered())
    {
        ImGui::SetTooltip(uniform_scale ? "Disable uniform scaling" : "Enable uniform scaling");
    }

    if (uniform_scale)
    {
        float scale = transform.scale.x;

        ImGui::SetNextItemWidth(-1.0f);

        if (ImGui::DragFloat("##UniformScale", &scale, scale_options.speed, scale_options.min_value,
                             scale_options.max_value, scale_options.format, scale_options.flags))
        {
            transform.scale = omega::Vector3(scale);
            changed = true;
        }
        if (active)
            *active |= ImGui::IsItemActive();
    }
    else
    {
        changed |= widgets::edit_vec3("##NonUniformScale", transform.scale, scale_options);
    }

    ImGui::PopID();

    return changed;
}

} // namespace omega_editor
