#include <omega_editor/editor.hpp>

#include <omega/core/math/angle.hpp>
#include <omega/core/math/quaternion.hpp>

#include <omega/engine/engine.hpp>

#include <omega/transform/transform.hpp>
#include <omega/camera/camera.hpp>
#include <omega/lighting/directional_light.hpp>
#include <omega/lighting/point_light.hpp>
#include <omega/lighting/spot_light.hpp>
#include <omega/atmosphere/atmosphere.hpp>
#include <omega/shadows/directional_shadow.hpp>
#include <omega/shadows/point_shadow.hpp>
#include <omega/shadows/spot_shadow.hpp>
#include <omega/shadows/shadow_caster.hpp>

#include <imgui.h>

#include <bit>

namespace
{

void draw_viewport_outline(const omega_editor::ViewportRect& rect)
{
    if (rect.size.x <= 0.0f || rect.size.y <= 0.0f)
        return;

    const ImVec2 min = rect.position;
    const ImVec2 max(rect.position.x + rect.size.x, rect.position.y + rect.size.y);
    ImDrawList* draw_list = ImGui::GetForegroundDrawList();

    draw_list->AddRect(min, max, IM_COL32(140, 150, 170, 150), 0.0f, 0, 1.0f);
}

template <typename TShadow> 
bool edit_shadow(TShadow& shadow, uint32_t min_resolution, uint32_t max_resolution)
{
    bool changed = false;

    // Shadow map
    if (ImGui::CollapsingHeader("Shadow Map", ImGuiTreeNodeFlags_DefaultOpen))
    {
        min_resolution = std::bit_floor(min_resolution);
        max_resolution = std::bit_floor(max_resolution);

        if (ImGui::BeginCombo("Resolution", std::to_string(shadow.map.resolution).c_str()))
        {
            for (uint32_t resolution = min_resolution; resolution <= max_resolution;)
            {
                const bool selected = shadow.map.resolution == resolution;
                if (ImGui::Selectable(std::to_string(resolution).c_str(), selected))
                {
                    shadow.map.resolution = resolution;
                    changed = true;
                }

                if (selected)
                    ImGui::SetItemDefaultFocus();

                if (resolution >= max_resolution)
                    break;

                resolution *= 2;
            }

            ImGui::EndCombo();
        }

        const uint32_t resolution = std::bit_floor(shadow.map.resolution);
        if (shadow.map.resolution != resolution)
        {
            shadow.map.resolution = resolution;
            changed = true;
        }
    }

    // Shadow comparison
    if (ImGui::CollapsingHeader("Shadow Comparison", ImGuiTreeNodeFlags_DefaultOpen))
    {
        changed |= ImGui::DragFloat("Depth Bias", &shadow.compare.depth_bias, 0.0001f, 0.0f, 0.1f, "%.5f");
        changed |= ImGui::DragFloat("Normal Bias", &shadow.compare.normal_bias, 0.001f, 0.0f, 1.0f, "%.4f");
    }

    // Shadow filtering
    if (ImGui::CollapsingHeader("Shadow Filtering", ImGuiTreeNodeFlags_DefaultOpen))
    {
        auto& filter = shadow.filter;
        const char* modes[] = {"Hard", "PCF", "PCSS"};
        int mode = static_cast<int>(filter.mode);
        if (ImGui::Combo("Filter Mode", &mode, modes, IM_ARRAYSIZE(modes)))
        {
            filter.mode = static_cast<omega::ShadowFilterMode>(mode);
            changed = true;
        }

        if (filter.mode == omega::ShadowFilterMode::PCF || filter.mode == omega::ShadowFilterMode::PCSS)
        {
            changed |= ImGui::DragFloat("Filter Radius", &filter.radius, 0.1f, 0.0f, 32.0f, "%.2f texels");
            int filter_samples = static_cast<int>(filter.filter_samples);
            if (ImGui::SliderInt("Filter Samples", &filter_samples, 1, 64))
            {
                filter.filter_samples = static_cast<uint32_t>(filter_samples);
                changed = true;
            }
        }

        if (filter.mode == omega::ShadowFilterMode::PCSS)
        {
            changed |= ImGui::DragFloat("Light Size", &filter.light_size, 0.005f, 0.0f, 10.0f, "%.4f");
            changed |= ImGui::DragFloat("Max Filter Radius", &filter.max_radius, 0.25f, 0.0f, 64.0f, "%.2f texels");
            int blocker_samples = static_cast<int>(filter.blocker_samples);
            if (ImGui::SliderInt("Blocker Samples", &blocker_samples, 1, 64))
            {
                filter.blocker_samples = static_cast<uint32_t>(blocker_samples);
                changed = true;
            }

            if (filter.max_radius < filter.radius)
            {
                filter.max_radius = filter.radius;
                changed = true;
            }
        }
    }

    return changed;
}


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

Editor::Editor(omega::Engine& engine)
    : m_engine(engine), m_camera_viewport(engine.components()), m_viewport_toolbar(engine.components(), m_camera_entity)
{
}

void Editor::initialize()
{
    create_editor_camera();

    register_component_editors();

    m_hierarchy_panel.set_content(m_hierarchy_content);
    m_properties_panel.add_content(m_inspection_content);
    m_properties_panel.add_content(m_editor_camera_content);
    m_properties_panel.add_content(m_performance_content);
}

void Editor::render()
{
    m_camera_changed = validate_camera_selection();

    // Fullscreen shortcut
    if (ImGui::IsKeyPressed(ImGuiKey_F11, false))
    {
        m_camera_viewport.toggle_fullscreen();
        m_viewport_toolbar.show();
    }

    // Editor panels
    if (!m_camera_viewport.fullscreen())
    {
        m_hierarchy_panel.render();
        m_properties_panel.render();
    }

    // Viewport toolbar
    const ViewportToolbarAction action = m_viewport_toolbar.render(m_camera_viewport, m_transform_gizmo);
    switch (action)
    {
    case ViewportToolbarAction::ToggleFullscreen:
    {
        m_camera_viewport.toggle_fullscreen();
        m_viewport_toolbar.show();
        break;
    }
    case ViewportToolbarAction::CameraChanged:
    {
        m_camera_changed = true;
        break;
    }
    case ViewportToolbarAction::None:
        break;
    }

    update_camera_viewport();

    if (!m_camera_viewport.fullscreen())
        draw_viewport_outline(m_camera_viewport.rect());

    update_editor_camera();

    if (m_camera_viewport.camera().entity == m_camera_entity)
        render_transform_gizmo();
}

omega::Entity Editor::editor_camera() const
{
    return m_camera_entity;
}

const CameraViewport& Editor::camera_viewport() const
{
    return m_camera_viewport;
}

bool Editor::camera_changed() const
{
    return m_camera_changed;
}

void Editor::create_editor_camera() 
{
    m_camera_entity = m_engine.entities().create_entity();

    omega::Transform transform;
    transform.position = {0.0f, 2.0f, 0.0f};
    transform.rotation = omega::Quaternion{0.70710678f, 0.0f, -0.70710678f, 0.0f};

    m_engine.components().add(m_camera_entity, transform);

    omega::PerspectiveCamera camera;
    camera.proj.aspect_ratio = m_camera_viewport.aspect_ratio();
    camera.proj.field_of_view = omega::radians(60.0f);
    camera.proj.near_plane = 0.1f;
    camera.proj.far_plane = 100.0f;

    m_engine.components().add(m_camera_entity, camera);

    omega::OrthogonalCamera orthographic;
    orthographic.proj.left = -8.0f;
    orthographic.proj.right = 8.0f;
    orthographic.proj.bottom = -4.5f;
    orthographic.proj.top = 4.5f;
    orthographic.proj.near_plane = 0.1f;
    orthographic.proj.far_plane = 100.0f;

    m_engine.components().add(m_camera_entity, orthographic);

    m_camera_viewport.set_camera({m_camera_entity, omega::CameraType::Perspective});
}

bool Editor::validate_camera_selection()
{
    const CameraSelection selection = m_camera_viewport.camera();

    if (selection.entity == m_camera_entity && selection.type == omega::CameraType::Perspective)
        return false;

    auto& components = m_engine.components();

    bool valid = m_engine.entities().is_alive(selection.entity);

    if (valid)
    {
        switch (selection.type)
        {
        case omega::CameraType::Perspective:
            valid = components.has<omega::PerspectiveCamera>(selection.entity);
            break;

        case omega::CameraType::Orthographic:
            valid = components.has<omega::OrthogonalCamera>(selection.entity);
            break;

        default:
            valid = false;
            break;
        }
    }

    if (valid)
        return false;

    m_camera_viewport.set_camera({m_camera_entity, omega::CameraType::Perspective});

    return true;
}

void Editor::register_component_editors()
{
    m_component_editors.register_component<omega::Transform>
    (
        "Transform",
        [](omega::Transform& transform)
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
                }

                changed = true;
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
    );

    m_component_editors.register_component<omega::PerspectiveCamera>
    (
        "Perspective Camera",
        [](omega::PerspectiveCamera& camera)
        {
            bool changed = false;
            auto& proj = camera.proj;

            float fov = omega::degrees(proj.field_of_view);

            if (ImGui::DragFloat("Field of View", &fov, 0.5f, 1.0f, 179.0f))
            {
                proj.field_of_view = omega::radians(fov);
                changed = true;
            }

            changed |= ImGui::DragFloat("Aspect Ratio", &proj.aspect_ratio, 0.01f, 0.01f, 10.0f);
            changed |= ImGui::DragFloat("Near Plane", &proj.near_plane, 0.01f, 0.001f);
            changed |= ImGui::DragFloat("Far Plane", &proj.far_plane, 1.0f, proj.near_plane);

            return changed;
        }
    );

    m_component_editors.register_component<omega::OrthogonalCamera>
    (
        "Orthographic Camera",
        [](omega::OrthogonalCamera& camera)
        {
            bool changed = false;
            auto& proj = camera.proj;

            changed |= ImGui::DragFloat("Left", &proj.left, 0.1f);
            changed |= ImGui::DragFloat("Right", &proj.right, 0.1f);
            changed |= ImGui::DragFloat("Bottom", &proj.bottom, 0.1f);
            changed |= ImGui::DragFloat("Top", &proj.top, 0.1f);
            changed |= ImGui::DragFloat("Near Plane", &proj.near_plane, 0.01f);
            changed |= ImGui::DragFloat("Far Plane", &proj.far_plane, 1.0f);

            return changed;
        }
    );

    m_component_editors.register_component<omega::DirectionalLight>
    (
        "Directional Light",
        [](omega::DirectionalLight& light)
        {
            bool changed = false;

            changed |= ImGui::ColorEdit3("Color", &light.color.x);
            changed |= ImGui::DragFloat("Intensity", &light.intensity, 0.1f, 0.0f);

            return changed;
        }
    );

    m_component_editors.register_component<omega::PointLight>
    (
        "Point Light",
        [](omega::PointLight& light)
        {
            bool changed = false;

            changed |= ImGui::ColorEdit3("Color", &light.color.x);
            changed |= ImGui::DragFloat("Intensity", &light.intensity, 0.1f, 0.0f);
            changed |= ImGui::DragFloat("Range", &light.range, 0.1f, 0.0f);

            return changed;
        }
    );

    m_component_editors.register_component<omega::SpotLight>
    (
        "Spot Light",
        [](omega::SpotLight& light)
        {
            bool changed = false;

            changed |= ImGui::ColorEdit3("Color", &light.color.x);
            changed |= ImGui::DragFloat("Intensity", &light.intensity, 0.1f, 0.0f);
            changed |= ImGui::DragFloat("Range", &light.range, 0.1f, 0.0f);

            float inner_angle = omega::degrees(light.inner_angle);
            float outer_angle = omega::degrees(light.outer_angle);

            if (ImGui::DragFloat("Inner Angle", &inner_angle, 0.5f, 0.0f, 180.0f))
            {
                light.inner_angle = omega::radians(inner_angle);
                changed = true;
            }

            if (ImGui::DragFloat("Outer Angle", &outer_angle, 0.5f, 0.0f, 180.0f))
            {
                light.outer_angle = omega::radians(outer_angle);
                changed = true;
            }

            return changed;
        }
    );

    m_component_editors.register_component<omega::Atmosphere>
    (
        "Atmosphere",
        [](omega::Atmosphere& atmosphere)
        {
            bool changed = false;

            constexpr float max_float = std::numeric_limits<float>::max();

            // Planet
            changed |= ImGui::DragFloat("Planet Radius", &atmosphere.planet_radius, 100.0f, 1.0f, max_float);
            changed |= ImGui::DragFloat("Atmosphere Radius", &atmosphere.atmosphere_radius, 100.0f, atmosphere.planet_radius + 1.0f, max_float);

            // Keep the atmosphere larger than the planet
            if (atmosphere.atmosphere_radius <= atmosphere.planet_radius)
            {
                atmosphere.atmosphere_radius = atmosphere.planet_radius + 1.0f;
                changed = true;
            }

            // Atmospheric density
            changed |= ImGui::DragFloat("Rayleigh Scale Height", &atmosphere.rayleigh_scale_height, 10.0f, 1.0f, max_float);
            changed |= ImGui::DragFloat("Mie Scale Height", &atmosphere.mie_scale_height, 10.0f, 1.0f, max_float);

            // Scattering coefficients
            changed |= ImGui::DragFloat3("Rayleigh Scattering", &atmosphere.rayleigh_scattering.x, 1e-7f, 0.0f, max_float, "%.8f");
            changed |= ImGui::DragFloat("Mie Scattering", &atmosphere.mie_scattering, 1e-7f, 0.0f, max_float, "%.8f");
            changed |= ImGui::SliderFloat("Mie Anisotropy", &atmosphere.mie_anisotropy, -0.99f, 0.99f);
            changed |= ImGui::DragFloat("Ground Offset", &atmosphere.ground_offset, 0.1f, 0.0f, max_float);

            return changed;
        }
    );

    m_component_editors.register_component<omega::DirectionalShadow>
    (
        "Directional Shadow",
        [](omega::DirectionalShadow& shadow)
        {
            bool changed = edit_shadow(shadow, 256, 4096);
            changed |= edit_shadow_cascades(shadow.cascades, shadow.map.resolution);
            return changed;
        }
    );

    m_component_editors.register_component<omega::PointShadow>
    (
        "Point Shadow",
        [](omega::PointShadow& shadow)
        {
            return edit_shadow(shadow, 128, 2048);
        }
    );

    m_component_editors.register_component<omega::SpotShadow>
    (
        "Spot Shadow",
        [](omega::SpotShadow& shadow)
        {
            return edit_shadow(shadow, 128, 1024);
        }
    );

    m_component_editors.register_component<omega::ShadowCaster>
    (
        "Shadow Caster",
        [](omega::ShadowCaster& shadow)
        {
            return false;
        }
    );
}

void Editor::update_editor_camera()
{
    m_editor_camera_controller.update(ImGui::GetIO().DeltaTime, m_camera_viewport, m_editor_camera_controls, m_engine, m_camera_entity, m_selected_entity);
}

void Editor::update_camera_viewport()
{
    const ImGuiViewport* viewport = ImGui::GetMainViewport();

    const ImVec2 origin = viewport->WorkPos;
    const ImVec2 size = viewport->WorkSize;

    ViewportRect available{origin, size};

    if (!m_camera_viewport.fullscreen())
    {
        constexpr float padding = 8.0f;

        const PanelBounds& left = m_left_slot.bounds();
        const PanelBounds& right = m_right_slot.bounds();

        const float x_min = left.x + left.width + padding;
        const float x_max = right.x - padding;

        available.position.x = x_min;
        available.size.x = std::max(0.0f, x_max - x_min);
    }

    m_camera_viewport.update(available);
}

void Editor::render_transform_gizmo() 
{
    const CameraSelection selection = m_camera_viewport.camera();

    const omega::CameraData& camera_data = m_engine.cameras().get_camera_data(selection.entity, selection.type);
    m_transform_gizmo.render(m_camera_viewport, m_selected_entity, camera_data.view, camera_data.projection,
                             m_engine.components(), m_engine.transforms(), m_engine.hierarchy(),
                             m_editor_camera_controller.is_navigating());
}

} // namespace omega_editor