#include <omega_editor/inspectors/camera_icons.hpp>
#include <omega_editor/layout/action_icons.hpp>
#include <omega_editor/inspectors/editor_camera_inspector.hpp>
#include <omega_editor/inspectors/inspector_registry.hpp>
#include <omega_editor/inspectors/scoped_inspector_id.hpp>

#include <omega_editor/component_editor/component_editor_registry.hpp>
#include <omega_editor/camera/editor_camera_controls.hpp>
#include <omega_editor/layout/property_section.hpp>
#include <omega_editor/widgets/component_header.hpp>
#include <omega_editor/widgets/inspector.hpp>
#include <omega_editor/widgets/scalar_editor.hpp>
#include <omega_editor/icons/icons.hpp>
#include <omega_editor/ui/fonts.hpp>

#include <omega/engine/engine.hpp>
#include <omega_ecs/entity/entity_system.hpp>
#include <omega_ecs/component/component_system.hpp>

#include <imgui.h>

#include <initializer_list>

namespace omega_editor
{

namespace
{

void navigation_group(const char* label)
{
    const omega_editor::fonts::ScopedFont font(omega_editor::fonts::medium());

    ImGui::TextDisabled("%s", label);
}

void navigation_property(const char* label, float& value, float minimum, float maximum, const char* format,
                         bool logarithmic = true)
{
    ImGui::PushID(label);

    omega_editor::widgets::property(label);

    if (logarithmic)
    {
        omega_editor::widgets::edit_log_float("##Value", value, minimum, maximum, format);
    }
    else
    {
        ImGui::SliderFloat("##Value", &value, minimum, maximum, format, ImGuiSliderFlags_AlwaysClamp);
    }

    ImGui::PopID();
}

void draw_keycap(const char* label)
{
    const omega_editor::fonts::ScopedFont font(omega_editor::fonts::medium());

    const ImGuiStyle& style = ImGui::GetStyle();

    const ImVec2 text_size = ImGui::CalcTextSize(label);

    const ImVec2 padding(style.FramePadding.x, style.FramePadding.y * 0.5f);

    const ImVec2 size(text_size.x + padding.x * 2.0f, text_size.y + padding.y * 2.0f);

    ImGui::Dummy(size);

    if (!ImGui::IsItemVisible())
        return;

    ImDrawList* draw = ImGui::GetWindowDrawList();

    const ImVec2 min = ImGui::GetItemRectMin();
    const ImVec2 max = ImGui::GetItemRectMax();

    draw->AddRectFilled(min, max, ImGui::GetColorU32(ImGuiCol_FrameBg), style.FrameRounding);

    draw->AddRect(min, max, ImGui::GetColorU32(ImGuiCol_Border), style.FrameRounding);

    draw->AddText(ImVec2(min.x + padding.x, min.y + padding.y), ImGui::GetColorU32(ImGuiCol_Text), label);
}

void draw_binding_keys(std::initializer_list<const char*> keys)
{
    const float spacing = ImGui::GetStyle().ItemInnerSpacing.x;

    bool first = true;

    for (const char* key : keys)
    {
        if (!first)
        {
            ImGui::SameLine(0.0f, spacing);

            ImGui::TextDisabled("+");

            ImGui::SameLine(0.0f, spacing);
        }

        draw_keycap(key);

        first = false;
    }
}

void binding_row(const char* action, std::initializer_list<const char*> keys)
{
    ImGui::TableNextRow();

    if (ImGui::TableSetColumnIndex(0))
    {
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(action);
    }

    if (ImGui::TableSetColumnIndex(1))
    {
        draw_binding_keys(keys);
    }
}

bool begin_binding_group(const char* label, const char* id)
{
    {
        const omega_editor::fonts::ScopedFont font(omega_editor::fonts::medium());

        ImGui::TextDisabled("%s", label);
    }

    constexpr ImGuiTableFlags flags = ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_NoSavedSettings;

    if (!ImGui::BeginTable(id, 2, flags))
        return false;

    ImGui::TableSetupColumn("Action", ImGuiTableColumnFlags_WidthStretch, 1.0f);

    ImGui::TableSetupColumn("Binding", ImGuiTableColumnFlags_WidthStretch, 1.3f);

    return true;
}

} // namespace

EditorCameraInspector::EditorCameraInspector(omega::Engine& engine, EditorCameraControls& controls,
                                             ComponentEditorRegistry& registry)
    : m_engine(engine), m_controls(controls), m_registry(registry)
{
}

void EditorCameraInspector::render(omega::Entity entity)
{
    if (!m_engine.entities().is_alive(entity))
    {
        ImGui::TextDisabled("Editor camera unavailable.");
        return;
    }

    render_header(entity);

    ImGui::Spacing();

    render_navigation_settings();
    render_navigation_bindings();

    ImGui::Spacing();

    {
        const fonts::ScopedFont font(fonts::medium());

        ImGui::TextDisabled("Camera Components");
    }

    ImGui::Spacing();

    render_components(entity);
}

void EditorCameraInspector::render_header(omega::Entity entity)
{
    const ImGuiStyle& style = ImGui::GetStyle();

    const float icon_background_size = ImGui::GetTextLineHeightWithSpacing() * 2.0f;

    const float icon_size = icon_background_size * 0.65f;

    ImGui::Dummy(ImVec2(icon_background_size, icon_background_size));

    if (ImGui::IsItemVisible())
    {
        ImDrawList* draw = ImGui::GetWindowDrawList();

        const ImVec2 min = ImGui::GetItemRectMin();
        const ImVec2 max = ImGui::GetItemRectMax();

        draw->AddRectFilled(min, max, ImGui::GetColorU32(ImGuiCol_FrameBg), style.FrameRounding);

        const ImVec2 position((min.x + max.x - icon_size) * 0.5f, (min.y + max.y - icon_size) * 0.5f);

        icons::draw_camera(draw, position, icon_size, ImGui::GetColorU32(ImGuiCol_Text));
    }

    ImGui::SameLine(0.0f, style.ItemSpacing.x);

    ImGui::BeginGroup();

    {
        const fonts::ScopedFont font(fonts::semibold());

        ImGui::TextUnformatted("Editor Camera");
    }

    ImGui::TextDisabled("Internal editor entity");

    ImGui::EndGroup();

    ImGui::Spacing();

    ImGui::TextDisabled("Entity %u | Generation %u", entity.index, entity.generation);

    ImGui::Spacing();
    ImGui::Separator();
}

void EditorCameraInspector::render_navigation_settings()
{
    ImGui::PushID("NavigationSettings");

    if (begin_property_section("NavigationSection"))
    {
        const auto header =
            widgets::component_header("Navigation", icons::draw_navigation, !m_navigation_initialized, false);

        m_navigation_initialized = true;

        if (header.opened)
        {
            ImGui::Spacing();

            // Movement
            navigation_group("Movement");

            if (widgets::begin_properties("MovementProperties"))
            {
                navigation_property("Movement Speed", m_controls.movement_speed, 0.1f, 100.0f, "%.2f");

                navigation_property("Boost Multiplier", m_controls.boost_multiplier, 1.0f, 10.0f, "%.1fx", false);

                ImGui::EndTable();
            }

            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            // Rotation
            navigation_group("Rotation");

            if (widgets::begin_properties("RotationProperties"))
            {
                navigation_property("Look Sensitivity", m_controls.look_sensitivity, 0.01f, 2.0f, "%.2f");

                navigation_property("Orbit Sensitivity", m_controls.orbit_sensitivity, 0.01f, 2.0f, "%.2f");

                ImGui::EndTable();
            }

            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            // Translation and zoom
            navigation_group("Translation & Zoom");

            if (widgets::begin_properties("TranslationProperties"))
            {
                navigation_property("Pan Sensitivity", m_controls.pan_sensitivity, 0.01f, 10.0f, "%.2f");

                navigation_property("Dolly Sensitivity", m_controls.dolly_sensitivity, 0.01f, 10.0f, "%.2f");

                ImGui::EndTable();
            }
        }
    }

    end_property_section();

    ImGui::PopID();
}

void EditorCameraInspector::render_navigation_bindings()
{
    ImGui::PushID("NavigationBindings");

    if (begin_property_section("ControlsSection"))
    {
        const auto header = widgets::component_header("Controls", icons::draw_keyboard, false, false);

        if (header.opened)
        {
            ImGui::Spacing();

            // Free-fly navigation
            if (begin_binding_group("Free-fly", "FreeFlyBindings"))
            {
                binding_row("Look Around", {"RMB", "Mouse"});
                binding_row("Move", {"RMB", "W/A/S/D"});
                binding_row("Move Up / Down", {"RMB", "E/Q"});
                binding_row("Move Faster", {"RMB", "Shift"});
                binding_row("Pan", {"MMB", "Mouse"});
                binding_row("Dolly", {"Wheel"});
                binding_row("Adjust Speed", {"RMB", "Wheel"});

                ImGui::EndTable();
            }

            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            // Orbit navigation
            if (begin_binding_group("Orbit", "OrbitBindings"))
            {
                binding_row("Orbit", {"Alt", "LMB"});
                binding_row("Pan", {"Alt", "MMB"});
                binding_row("Dolly", {"Alt", "RMB"});
                binding_row("Zoom", {"Alt", "Wheel"});

                ImGui::EndTable();
            }

            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            // Selection navigation
            if (begin_binding_group("Selection", "SelectionBindings"))
            {
                binding_row("Focus Selection", {"F"});

                ImGui::EndTable();
            }
        }
    }

    end_property_section();

    ImGui::PopID();
}

void EditorCameraInspector::render_components(omega::Entity entity)
{
    auto& components = m_engine.components();

    for (ComponentEditor& editor : m_registry.editors())
    {
        if (!editor.has(entity, components))
            continue;

        ImGui::PushID(editor.type.name());

        if (begin_property_section("CameraComponent"))
        {
            const auto header = widgets::component_header(editor.name.c_str(), editor.icon, false, false);

            if (header.opened)
            {
                ImGui::Spacing();

                editor.draw(entity, components);
            }
        }

        end_property_section();

        ImGui::PopID();
    }
}

void register_editor_camera_inspector(InspectorRegistry& registry, const omega::Entity& camera_entity,
                                      EditorCameraInspector& inspector, const bool& in_prefab_mode)
{
    registry.register_inspector<omega::Entity>("EditorCameraInspector",
                                               {.priority = 10,
                                                .matches = [&camera_entity, &in_prefab_mode](omega::Entity entity)
                                                { return !in_prefab_mode && entity == camera_entity; },
                                                .render =
                                                    [&inspector](omega::Entity entity)
                                                {
                                                    const ScopedInspectorId scope("EditorCameraInspector");
                                                    inspector.render(entity);
                                                    return true;
                                                },
                                                .reset = {}});
}

} // namespace omega_editor
