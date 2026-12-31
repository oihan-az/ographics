#include <omega_editor/editor.hpp>
#include <omega_editor/settings/editor_settings.hpp>
#include <omega_editor/scene/scene_document.hpp>
#include <omega_editor/asset_authoring/register_asset_authoring.hpp>

#include <omega_editor/component_editor/register_component_editors.hpp>
#include <omega_editor/ui/imgui_layer.hpp>
#include <omega_editor/ui/fonts.hpp>
#include <omega_editor/widgets/icon_button.hpp>
#include <omega_editor/widgets/primary_button.hpp>

#include <omega/core/math/angle.hpp>
#include <omega/core/math/quaternion.hpp>
#include <omega_ecs/component/component_system.hpp>
#include <omega_scene/name/entity_name.hpp>
#include <omega_project/project.hpp>

#include <omega/engine/engine.hpp>
#include <omega_scene/transform/transform.hpp>
#include <omega_graphics/camera/camera.hpp>

#include <omega_editor/rendering/preview_renderer.hpp>
#include <omega_editor/rendering/editor_pipeline.hpp>
#include <omega_editor/assets/texture_thumbnail_cache.hpp>
#include <omega_editor/assets/rendered_thumbnail_cache.hpp>
#include <omega_editor/material_editor/material_editor_context.hpp>

#include <omega_editor/component_highlight/register_component_highlights.hpp>
#include <omega_editor/component_highlight/component_highlight_context.hpp>
#include <omega_editor/ui/visualization_colors.hpp>

#include <imgui.h>
#include <imgui_internal.h>

#include <algorithm>
#include <utility>

namespace omega_editor
{

namespace
{

bool references_asset(const nlohmann::json& data, std::span<const omega::PersistentAssetId> ids)
{
    if (const auto* value = data.get_ptr<const std::string*>())
        return std::ranges::find(ids, *value) != ids.end();

    if (data.is_array() || data.is_object())
        return std::ranges::any_of(data, [&](const auto& value) { return references_asset(value, ids); });

    return false;
}

void require_no_saved_scene_references(const omega::Project& project, std::span<const omega::PersistentAssetId> ids)
{
    const auto directory = project.scenes_directory();
    if (!std::filesystem::exists(directory))
        return;

    for (const auto& entry : std::filesystem::recursive_directory_iterator(directory))
    {
        if (entry.is_symlink() || !entry.is_regular_file() || entry.path().extension() != ".scene")
            continue;

        const auto scene = omega::SceneSerializer::load(entry.path());
        for (const auto& entity : scene.entities)
            for (const auto& [_, component] : entity.components)
                if (references_asset(component.data, ids))
                    throw std::runtime_error("Asset is referenced by saved scene " + entry.path().filename().string());
    }
}

} // namespace

Editor::Editor(omega::Engine& engine, SceneDocument& document, omega::importing::AssetFileImporter& importer,
               std::span<const EditorModule> modules, ConsoleLog& log)
    : m_engine(engine),
      m_document(document),
      m_modules(modules),
      m_asset_importer(importer),
      m_camera_viewport(engine.components(), document),
      m_viewport_toolbar(engine.components(), m_camera_entity),
      m_console_panel(log)
{
}

Editor::~Editor()
{
    cancel_camera_navigation();
    m_asset_importer.set_import_history({});
    m_engine.graphics().wait();

    if (m_rendered_thumbnails && m_preview_renderer)
        m_preview_renderer->clear(*m_rendered_thumbnails);
    m_rendered_thumbnails.reset();
    m_texture_thumbnails.reset();
}

void Editor::initialize()
{
    create_editor_camera();
    m_recording_panel.initialize();
    bind_editing_world();

    register_component_editors(m_component_editors);

    register_asset_authoring(m_asset_authoring, m_engine.prefabs());
    m_asset_authoring.set_scene_asset_use_check(
        [this, &document = m_document, &assets = m_engine.project_assets(),
         &projects = m_engine.projects()](std::span<const omega::PersistentAssetId> ids)
        {
            if (m_in_prefab_mode)
                m_prefab_inspector.require_assets_unused(assets.registry(), ids);
            document.require_assets_unused(assets.registry(), ids);
            if (const auto* project = projects.active_project())
                require_no_saved_scene_references(*project, ids);
        });
    m_asset_authoring.set_lifecycle_history(
        [this](std::string label, std::span<const omega::ErasedHandle> handles, bool created)
        { record_asset_lifecycle(std::move(label), handles, created); });
    m_asset_importer.set_import_history([this](std::span<const omega::ErasedHandle> handles)
                                        { record_asset_lifecycle("Import Asset", handles, true); });
    m_asset_authoring.set_rename_history(
        [this](std::function<bool(bool)> replay)
        {
            m_document.record_applied_edit("Rename Asset", std::move(replay), SceneDocument::HistoryIcon::Rename,
                                           SceneDocument::HistoryScope::Asset, 0);
        });
    for (const auto& module : m_modules)
    {
        if (module.register_tools)
            module.register_tools(m_engine, {m_component_editors, m_component_highlights, m_material_editors,
                                             m_render_feature_editors, m_asset_authoring});
        if (!m_preview_module && module.create_preview_pipeline)
            m_preview_module = &module;
    }

    // Material selection handlers depend on the material editors contributed by modules
    register_asset_selection_handlers();
    register_inspectors();
    register_component_highlights(m_component_highlights);

    // Hierarchy
    m_hierarchy_panel.set_content(m_hierarchy_content);

    // Assets
    m_assets_panel.add_content(m_asset_browser);
    m_assets_panel.add_content(m_console_panel);
    m_assets_panel.add_content(m_performance_content);
    m_assets_panel.add_content(m_recording_panel);
    m_asset_browser.open_project(*m_engine.projects().active_project());

    // Thumbnail providers
    const auto mesh_thumbnail = [this](omega::MeshHandle handle)
    {
        return m_asset_browser.mesh_thumbnail(handle, true);
    };

    const auto texture_thumbnail = [this](omega::TextureHandle handle)
    {
        return m_asset_browser.texture_thumbnail(handle);
    };

    const auto material_thumbnail = [this](const widgets::AssetBrowserKey& key)
    {
        return m_asset_browser.material_thumbnail(key, true);
    };

    // Typed widget callbacks forward navigation through the registry
    const auto select_mesh = [this](omega::MeshHandle handle)
    {
        m_asset_selection.navigate(omega::ErasedHandle::from(handle));
    };

    const auto select_texture = [this](omega::TextureHandle handle)
    {
        m_asset_selection.navigate(omega::ErasedHandle::from(handle));
    };

    const auto select_material = [this](const widgets::AssetBrowserKey& key)
    {
        m_asset_selection.navigate(key);
    };

    // Shared material editor context
    MaterialEditorContext material_context{.assets = m_engine.graphics().assets(),
                                           .editors = m_material_editors,
                                           .select_material = select_material,
                                           .texture_thumbnail = texture_thumbnail,
                                           .select_texture = select_texture,
                                           .material_thumbnail = material_thumbnail};

    // Material inspector
    m_material_inspector.set_context(material_context);

    ComponentEditorContext component_context{.materials = std::move(material_context),
                                             .meshes = {.assets = m_engine.graphics().assets(),
                                                        .mesh_thumbnail = mesh_thumbnail,
                                                        .select_mesh = select_mesh}};
    m_entity_inspector.set_context(std::move(component_context));

    if (m_preview_module)
        m_preview_renderer =
            std::make_unique<PreviewRenderer>(m_engine.graphics(), m_preview_module->create_preview_pipeline);
}

void Editor::begin_preview_frame()
{
    const uint32_t frame_index = m_engine.graphics().current_frame();
    if (m_texture_thumbnails)
        m_texture_thumbnails->begin_frame(frame_index);
    if (m_rendered_thumbnails)
        m_rendered_thumbnails->begin_frame(frame_index);
}

void Editor::record_asset_lifecycle(std::string label, std::span<const omega::ErasedHandle> handles, bool created)
{
    auto& assets = m_engine.project_assets();
    omega::ProjectAssetSystem::AssetIds ids;
    ids.reserve(handles.size());
    for (const auto handle : handles)
    {
        const auto* id = assets.registry().find_id(handle);
        if (!id)
            throw std::logic_error("Asset operation did not register its asset");
        ids.push_back(*id);
    }

    auto membership = assets.membership_edit(std::move(ids), m_asset_authoring.scene_asset_use_check());
    m_document.record_asset_lifecycle(
        std::move(label),
        [membership = std::move(membership), created](bool forward) { return membership(forward == created); },
        created ? SceneDocument::HistoryIcon::Create : SceneDocument::HistoryIcon::Delete, created);
}

void Editor::validate_selection()
{
    const Selection& selection = m_selection.get();

    if (const auto* entity = std::get_if<omega::Entity>(&selection))
    {
        if (!editing_world().entities.is_valid(*entity))
            m_selection.clear();

        return;
    }

    if (const auto* asset = std::get_if<omega::ErasedHandle>(&selection))
    {
        if (m_engine.project_assets().is_detached(*asset) || !m_asset_selection.is_valid(*asset))
            m_selection.clear();
    }
}

void Editor::render(const RecentProjects& recent_projects, std::string_view scene_name, bool scene_dirty,
                    bool assets_dirty, bool input_blocked)
{
    m_asset_browser.set_scene_open_enabled(!m_in_prefab_mode);
    m_assets_panel.set_unsaved_status(assets_dirty);
    const auto world = editing_world();
    auto& window = m_engine.platform().window();

    if (input_blocked)
    {
        m_assets_panel.clear_file_drop_target();
        static_cast<void>(m_file_drops.take_events());
    }
    else
    {
        process_file_drops();
    }

    begin_preview_frame();

    validate_selection();

    m_camera_changed = validate_camera_selection();

    // Apply pending display mode transitions
    if (m_pending_display_mode)
    {
        m_camera_viewport.set_display_mode(*m_pending_display_mode);

        m_pending_display_mode.reset();
    }

    if (!input_blocked && !ImGui::GetIO().WantTextInput && ImGui::GetIO().KeyCtrl &&
        ImGui::IsKeyPressed(ImGuiKey_S, false))
    {
        if (m_in_prefab_mode)
            m_apply_prefab_requested = true;
        else
            m_scene_request = ImGui::GetIO().KeyShift ? SceneMenuAction::SaveSceneAs : SceneMenuAction::SaveAll;
    }

    const bool history_shortcut = !input_blocked && !ImGui::GetIO().WantTextInput && ImGui::GetIO().KeyCtrl &&
                                  !ImGui::IsAnyItemActive() && !world.document.is_transform_editing();
    const bool undo_pressed = history_shortcut && !ImGui::GetIO().KeyShift && ImGui::IsKeyPressed(ImGuiKey_Z, false);
    const bool redo_pressed = history_shortcut && (ImGui::IsKeyPressed(ImGuiKey_Y, false) ||
                                                   (ImGui::GetIO().KeyShift && ImGui::IsKeyPressed(ImGuiKey_Z, false)));

    const bool cancelled_transform =
        !input_blocked && ImGui::IsKeyPressed(ImGuiKey_Escape, false) && world.document.cancel_transform();

    // Display mode shortcuts
    if (!input_blocked && ImGui::IsKeyPressed(ImGuiKey_F11, false))
    {
        m_camera_viewport.toggle_display_mode(ImGui::GetIO().KeyShift ? ViewportDisplayMode::Immersive
                                                                      : ViewportDisplayMode::Expanded);
    }

    if (!input_blocked && !cancelled_transform && m_camera_viewport.is_immersive() &&
        ImGui::IsKeyPressed(ImGuiKey_Escape, false) &&
        !ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel))
    {
        m_camera_viewport.set_display_mode(ViewportDisplayMode::Workspace);
    }

    // Entire application client area
    const ImGuiViewport* viewport = ImGui::GetMainViewport();

    PanelBounds work_area{viewport->Pos.x, viewport->Pos.y, viewport->Size.x, viewport->Size.y};

    // Main menu bar
    if (!m_camera_viewport.is_immersive())
    {
        const auto* selected_entity = std::get_if<omega::Entity>(&m_selection.get());

        const auto* active_project = m_engine.projects().active_project();
        const MainMenuBarData data{
            .prefab_mode = m_in_prefab_mode,
            .editor_camera_selected = selected_entity && *selected_entity == world.camera,
            .recent_projects = recent_projects.entries(),
            .active_project = active_project ? active_project->manifest_path() : std::filesystem::path{},
            .scene_name = scene_name,
        };
        auto result = m_main_menu_bar.render(window, data);

        if (result.project_request && !input_blocked)
            m_project_request = std::move(result.project_request);
        if (result.scene_request && !input_blocked)
            m_scene_request = result.scene_request;
        const float menu_height = std::clamp(result.height, 0.0f, work_area.height);

        work_area.y += menu_height;
        work_area.height -= menu_height;

        switch (result.action)
        {
        case MainMenuBarAction::InspectEditorCamera:
        {
            m_selection.set(world.camera);
            m_inspect_pipeline = false;

            // The inspector must be visible
            m_camera_viewport.set_display_mode(ViewportDisplayMode::Workspace);

            break;
        }

        case MainMenuBarAction::None:
            break;
        }
    }
    else
    {
        window.set_title_bar_regions({});
    }

    if (redo_pressed)
        world.document.request_history(true);
    else if (undo_pressed)
        world.document.request_history(false);

    if (m_in_prefab_mode || !m_mode_error.empty())
        render_mode_bar(work_area, input_blocked);

    // Status bar
    PanelBounds status_bounds{};

    if (!m_camera_viewport.is_immersive())
    {
        const float status_height = std::clamp(m_status_bar.height(), 0.0f, work_area.height);
        status_bounds = {work_area.x, work_area.y + work_area.height - status_height, work_area.width, status_height};
        work_area.height -= status_height;
    }

    m_hierarchy_content.set_scene_state(m_in_prefab_mode ? m_prefab_inspector.name() : scene_name,
                                        m_in_prefab_mode ? m_prefab_inspector.dirty() : scene_dirty);

    m_recording_panel.begin_frame(!m_in_prefab_mode, input_blocked, m_pipeline);

    // Editor panels
    if (m_camera_viewport.is_workspace())
    {
        ImGui::BeginDisabled(input_blocked);
        render_panels(work_area);
        ImGui::EndDisabled();
    }

    // Available central viewport area
    ViewportRect available = camera_viewport_area(work_area);

    // Keep track of projection and camera changes
    // made through the viewport toolbar
    const CameraSelection previous_camera = m_camera_viewport.camera();
    const float previous_aspect = m_camera_viewport.aspect_ratio();

    // Viewport toolbar
    if (!m_camera_viewport.is_immersive() && available.size.y > m_viewport_toolbar.height())
    {
        const float toolbar_height = m_viewport_toolbar.height();

        std::optional<std::string> requested_pipeline;
        const ViewportToolbarAction action = m_viewport_toolbar.render(
            available, m_camera_viewport, m_transform_gizmo, m_highlight_settings,
            m_engine.graphics().scene_pipelines(), active_scene_pipeline(), requested_pipeline,
            m_pipeline ? &m_pipeline->debug_visualizations() : nullptr, !m_in_prefab_mode && !input_blocked);

        if (requested_pipeline && !m_in_prefab_mode)
            request_scene_pipeline(*requested_pipeline);

        // Reserve the toolbar space
        available.position.y += toolbar_height;
        available.size.y -= toolbar_height;

        switch (action)
        {
        case ViewportToolbarAction::ToggleExpanded:
        {
            m_pending_display_mode =
                m_camera_viewport.is_expanded() ? ViewportDisplayMode::Workspace : ViewportDisplayMode::Expanded;

            break;
        }

        case ViewportToolbarAction::ToggleImmersive:
        {
            m_pending_display_mode = ViewportDisplayMode::Immersive;

            break;
        }

        case ViewportToolbarAction::CameraChanged:
        {
            m_camera_changed = true;

            break;
        }

        case ViewportToolbarAction::InspectPipeline:
        {
            if (m_pipeline && !m_in_prefab_mode && !input_blocked)
            {
                m_selection.clear();
                m_inspect_pipeline = true;
                m_pending_display_mode = ViewportDisplayMode::Workspace;
            }
            break;
        }

        case ViewportToolbarAction::None:
            break;
        }
    }

    const CameraSelection previous_render_camera = m_camera_viewport.render_camera();
    m_camera_viewport.set_preview_camera(m_recording_panel.update_preview());
    const bool recording_preview = m_camera_viewport.render_camera() != m_camera_viewport.camera();

    // Automatic aspect ratio is restricted to the
    // internal editor perspective camera
    const CameraSelection active_camera = m_camera_viewport.camera();
    const bool allow_auto_aspect = !recording_preview && active_camera.entity == world.camera;

    if (allow_auto_aspect && m_camera_viewport.auto_aspect_ratio())
        m_recording_panel.fit_native_viewport(available);

    // Update the actual scene viewport
    const bool auto_projection_changed = m_camera_viewport.update(available, allow_auto_aspect);
    const bool manual_projection_changed =
        previous_camera == active_camera && std::abs(previous_aspect - m_camera_viewport.aspect_ratio()) > 0.0001f;

    // Invalidate cached projection data immediately
    if (auto_projection_changed || manual_projection_changed)
    {
        world.cameras.invalidate(active_camera.entity, active_camera.type);

        // Also refresh camera-dependent rendering features
        m_camera_changed = true;
    }

    const bool follow_camera = m_recording_panel.follows_viewport();
    const bool camera_blocked = input_blocked || (recording_preview && !follow_camera) || !window.is_focused() ||
                                ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel);
    if (camera_blocked)
    {
        cancel_camera_navigation();
        ImGuizmo::Enable(false);
    }
    else
    {
        update_editor_camera();
        window.set_cursor_captured(m_editor_camera_controller.is_navigating());

        if (follow_camera)
            m_camera_viewport.set_preview_camera(m_recording_panel.update_preview());
        else if (!m_camera_viewport.is_immersive() && active_camera.entity == world.camera)
            render_transform_gizmo();
    }

    if (previous_camera != active_camera || previous_render_camera != m_camera_viewport.render_camera() ||
        m_recording_panel.preview_camera_changed())
        m_camera_changed = true;

    world.document.end_transform_frame();
    world.document.end_history_frame(ImGui::GetActiveID());

    // Collect world-space selection highlights
    update_selection_highlights();

    // Status bar
    if (!m_camera_viewport.is_immersive())
    {
        render_status_bar(status_bounds, input_blocked);
    }

    if (!input_blocked)
        render_import_errors();

    const bool popup_open = ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel);

    // File drops require the asset panels
    if (input_blocked || !m_camera_viewport.is_workspace() || popup_open)
    {
        m_assets_panel.clear_file_drop_target();
    }

    // Native window interactions must not interfere
    // with immersive mode or popup interactions
    if (input_blocked || m_camera_viewport.is_immersive() || popup_open)
    {
        window.set_title_bar_regions({});
    }
}

EditingWorld Editor::editing_world() const
{
    if (m_in_prefab_mode)
        return m_prefab_inspector.world();

    return {m_engine.entities(),   m_engine.components(), m_engine.events(), m_engine.hierarchy(),
            m_engine.transforms(), m_engine.cameras(),    m_document,        m_camera_entity};
}

void Editor::bind_editing_world()
{
    const auto world = editing_world();
    m_camera_viewport.set_world(world.components, world.document);
    m_viewport_toolbar.set_world(world.components, world.camera);
    m_entity_inspector.set_world(world.entities, world.components, world.document);
    m_hierarchy_content.set_editing_world(world, m_in_prefab_mode);
    cancel_camera_navigation();
    m_editor_camera_controller = {};
    m_camera_viewport.set_camera({world.camera, omega::CameraType::Perspective});
    m_inspect_pipeline = false;
    m_highlight_draw_list.clear();
}

void Editor::request_scene_mode()
{
    if (!m_in_prefab_mode)
        return;

    if (m_prefab_inspector.dirty())
        m_confirm_leave = true;
    else
        m_leave_requested = true;
}

void Editor::update_editing_world()
{
    if (!m_in_prefab_mode)
        return;

    try
    {
        m_prefab_inspector.update();
    }
    catch (const std::exception& error)
    {
        m_mode_error = error.what();
        m_apply_prefab_requested = false;
        m_leave_requested = false;
    }
}

void Editor::process_mode_request(const std::function<void(std::string)>& install_pipeline)
{
    if (const auto request = m_prefab_inspector.take_edit_request(); request && !m_in_prefab_mode)
    {
        try
        {
            m_scene_selection = m_selection.get();
            m_scene_camera = m_camera_viewport.camera();
            m_scene_display_mode = m_camera_viewport.display_mode();
            const auto lighting = std::ranges::find_if(m_modules, [](const EditorModule& module)
                                                       { return module.create_prefab_environment != nullptr; });
            m_prefab_inspector.begin_edit(*request, m_engine.graphics().assets(),
                                          lighting == m_modules.end() ? nullptr : lighting->create_prefab_environment);
            m_in_prefab_mode = true;
            bind_editing_world();
            m_selection.set(m_prefab_inspector.root());
            m_camera_viewport.set_display_mode(ViewportDisplayMode::Workspace);
            install_pipeline(m_active_scene_pipeline);
            m_mode_error.clear();
        }
        catch (const std::exception& error)
        {
            m_in_prefab_mode = false;
            bind_editing_world();
            m_prefab_inspector.end_edit();
            m_selection.set(m_scene_selection);
            m_camera_viewport.set_camera(m_scene_camera);
            m_camera_viewport.set_display_mode(m_scene_display_mode);
            m_mode_error = error.what();
        }
    }

    if (!m_in_prefab_mode)
        return;

    if (std::exchange(m_apply_prefab_requested, false))
    {
        try
        {
            m_prefab_inspector.apply();
            m_mode_error.clear();
        }
        catch (const std::exception& error)
        {
            m_leave_requested = false;
            m_mode_error = error.what();
        }
    }

    if (std::exchange(m_leave_requested, false))
    {
        const auto draft_selection = m_selection.get();
        const auto draft_camera = m_camera_viewport.camera();
        const auto draft_display_mode = m_camera_viewport.display_mode();
        m_in_prefab_mode = false;
        bind_editing_world();
        m_camera_viewport.set_camera(m_scene_camera);
        m_camera_viewport.set_display_mode(m_scene_display_mode);
        try
        {
            install_pipeline(m_active_scene_pipeline);
            m_prefab_inspector.end_edit();
            m_selection.set(m_scene_selection);
            m_mode_error.clear();
        }
        catch (const std::exception& error)
        {
            m_in_prefab_mode = true;
            bind_editing_world();
            m_selection.set(draft_selection);
            m_camera_viewport.set_camera(draft_camera);
            m_camera_viewport.set_display_mode(draft_display_mode);
            m_mode_error = error.what();
        }
    }
}

void Editor::render_mode_bar(PanelBounds& bounds, bool input_blocked)
{
    const float height = ImGui::GetFrameHeight() + 2.0f * ImGui::GetStyle().WindowPadding.y;
    ImGui::SetNextWindowPos({bounds.x, bounds.y});
    ImGui::SetNextWindowSize({bounds.width, height});
    constexpr auto flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoMove;
    if (ImGui::Begin("##EditingMode", nullptr, flags))
    {
        ImGui::BeginDisabled(input_blocked);
        if (m_in_prefab_mode)
        {
            if (ImGui::Button("Scene"))
                request_scene_mode();
            ImGui::SameLine();
            ImGui::AlignTextToFramePadding();
            const auto name = m_prefab_inspector.name();
            ImGui::Text("/  %.*s%s", static_cast<int>(name.size()), name.data(),
                        m_prefab_inspector.dirty() ? " *" : "");
            ImGui::SameLine();
            ImGui::BeginDisabled(!m_prefab_inspector.dirty());
            if (widgets::primary_button("Apply", ImVec2(75, 0)))
                m_apply_prefab_requested = true;
            ImGui::EndDisabled();
        }

        if (!m_mode_error.empty())
        {
            if (m_in_prefab_mode)
                ImGui::SameLine();
            if (ImGui::Button("Dismiss"))
                m_mode_error.clear();
            ImGui::SameLine();
            ImGui::AlignTextToFramePadding();
            ImGui::TextUnformatted(m_mode_error.c_str());
        }
        ImGui::EndDisabled();

        if (std::exchange(m_confirm_leave, false))
            ImGui::OpenPopup("Unapplied Prefab Edits");
        if (ImGui::BeginPopupModal("Unapplied Prefab Edits", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
        {
            ImGui::TextUnformatted("Apply your prefab edits before returning to the scene?");
            if (widgets::primary_button("Apply", ImVec2(90, 0)))
            {
                m_apply_prefab_requested = true;
                m_leave_requested = true;
                ImGui::CloseCurrentPopup();
            }
            ImGui::SameLine();
            if (ImGui::Button("Discard", ImVec2(90, 0)))
            {
                m_leave_requested = true;
                ImGui::CloseCurrentPopup();
            }
            ImGui::SameLine();
            if (ImGui::Button("Cancel", ImVec2(90, 0)))
                ImGui::CloseCurrentPopup();
            ImGui::EndPopup();
        }
    }
    ImGui::End();
    bounds.y += height;
    bounds.height = std::max(0.0f, bounds.height - height);
}

void Editor::apply_pending_hierarchy_delete()
{
    m_hierarchy_content.apply_pending_delete();
}

void Editor::render_previews()
{
    if (!m_asset_browser.generate_thumbnails())
        return;

    // Texture thumbnails use CPU payloads even when there is no offscreen pipeline
    if (m_texture_thumbnails)
        m_texture_thumbnails->request_payloads();

    if (!m_preview_renderer || !m_rendered_thumbnails)
        return;

    omega::ScopedCpuTimer timer(m_engine.performance(), "Editor Previews");
    m_preview_renderer->render_pending(*m_rendered_thumbnails);
}

void Editor::update_texture_thumbnails()
{
    if (!m_asset_browser.generate_thumbnails())
        return;

    if (m_texture_thumbnails)
        m_texture_thumbnails->update();
}

void Editor::apply_preferences(const EditorWorkspacePreferences& settings)
{
    static_cast<EditorCameraPreferences&>(m_editor_camera_controls) = settings.camera;
    m_highlight_settings = settings.highlights;
    m_asset_browser.set_generate_thumbnails(settings.generate_thumbnails);
    m_transform_gizmo.set_snapping_enabled(settings.gizmo_snapping);
    m_transform_gizmo.set_translation_snap(settings.translation_snap);
    m_transform_gizmo.set_rotation_snap(settings.rotation_snap);
    m_transform_gizmo.set_scale_snap(settings.scale_snap);
}

void Editor::render_asset_settings(omega::AssetBudget& budget)
{
    m_asset_settings_content.render(budget);
}

void Editor::apply_asset_settings(const omega::AssetBudget& budget)
{
    m_engine.graphics().assets().budget() = budget;
}

EditorWorkspacePreferences Editor::preferences() const
{
    return {.asset_budget = m_engine.graphics().assets().budget(),
            .camera = m_editor_camera_controls,
            .highlights = m_highlight_settings,
            .generate_thumbnails = m_asset_browser.generate_thumbnails(),
            .gizmo_snapping = m_transform_gizmo.snapping_enabled(),
            .translation_snap = m_transform_gizmo.translation_snap(),
            .rotation_snap = m_transform_gizmo.rotation_snap(),
            .scale_snap = m_transform_gizmo.scale_snap()};
}

void Editor::set_pipeline(EditorPipeline& pipeline)
{
    m_pipeline = &pipeline;
    m_render_features_content.set_pipeline(m_in_prefab_mode ? nullptr : &pipeline);
}

std::string_view Editor::active_scene_pipeline() const
{
    return m_active_scene_pipeline;
}

void Editor::set_active_scene_pipeline(std::string id)
{
    m_active_scene_pipeline = std::move(id);
}

void Editor::request_scene_pipeline(std::string_view id)
{
    if (id == m_active_scene_pipeline)
        m_requested_scene_pipeline.reset();
    else
        m_requested_scene_pipeline = std::string(id);
}

std::optional<std::string> Editor::take_scene_pipeline_request()
{
    return std::exchange(m_requested_scene_pipeline, std::nullopt);
}

std::optional<ProjectMenuRequest> Editor::take_project_request()
{
    return std::exchange(m_project_request, std::nullopt);
}

std::optional<std::filesystem::path> Editor::take_browser_scene_request()
{
    return m_asset_browser.take_scene_request();
}

std::optional<SceneMenuAction> Editor::take_scene_request()
{
    return std::exchange(m_scene_request, std::nullopt);
}

void Editor::reset_scene_selection()
{
    m_selection.clear();
    m_inspect_pipeline = false;
    m_camera_viewport.set_camera({m_camera_entity, omega::CameraType::Perspective});
    cancel_camera_navigation();
}

void Editor::set_imgui_layer(ImGuiLayer& imgui)
{
    auto& graphics = m_engine.graphics();
    m_texture_thumbnails = std::make_unique<TextureThumbnailCache>(graphics, imgui);
    m_rendered_thumbnails = std::make_unique<RenderedThumbnailCache>(graphics, imgui);

    if (m_preview_renderer && m_preview_module->register_previews)
        m_preview_module->register_previews(*m_rendered_thumbnails, m_engine);

    m_asset_browser.set_thumbnail_caches(*m_rendered_thumbnails, *m_texture_thumbnails);
    m_texture_inspector.set_thumbnail_cache(*m_texture_thumbnails);
    m_mesh_inspector.set_thumbnail_cache(*m_rendered_thumbnails);
    m_prefab_inspector.set_thumbnail_cache(*m_rendered_thumbnails);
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

const SelectionHighlightSettings& Editor::highlight_settings() const
{
    return m_highlight_settings;
}

const HighlightDrawList& Editor::highlight_draw_list() const
{
    return m_highlight_draw_list;
}

void Editor::process_file_drops()
{
    auto batch = m_file_drops.take_events();

    if (batch.capture_failed)
    {
        m_import_errors.emplace_back("One or more dropped file paths "
                                     "could not be captured.");

        m_open_import_errors = true;
    }

    for (const auto& event : batch.events)
    {
        if (m_assets_panel.file_drop_target(event.x, event.y) != &m_asset_browser)
            continue;

        for (const auto& path : event.paths)
        {
            try
            {
                m_asset_browser.import_file(path);
            }
            catch (const std::exception& exception)
            {
                const auto utf8 = path.filename().u8string();
                const std::string filename(utf8.begin(), utf8.end());
                m_import_errors.push_back(filename + ": " + exception.what());
                m_open_import_errors = true;
            }
        }
    }

    // The following editor render will publish
    // the drop region for the next frame
    m_assets_panel.clear_file_drop_target();
}

void Editor::render_import_errors()
{
    if (m_open_import_errors)
    {
        ImGui::OpenPopup("Asset Import");

        m_open_import_errors = false;
    }

    if (!ImGui::BeginPopupModal("Asset Import", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
    {
        return;
    }

    ImGui::TextUnformatted("Some files could not be imported.");

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    ImGui::BeginChild(
        "##ImportErrors",
        ImVec2(500.0f, std::min(240.0f, std::max(64.0f, static_cast<float>(m_import_errors.size()) * 64.0f))),
        ImGuiChildFlags_Borders);

    for (size_t i = 0; i < m_import_errors.size(); ++i)
    {
        if (i > 0)
            ImGui::Separator();

        ImGui::TextWrapped("%s", m_import_errors[i].c_str());
    }

    ImGui::EndChild();

    ImGui::Spacing();

    if (ImGui::Button("Close", ImVec2(100.0f, 0.0f)))
    {
        m_import_errors.clear();

        ImGui::CloseCurrentPopup();
    }

    ImGui::EndPopup();
}

void Editor::create_editor_camera()
{
    m_camera_entity = m_engine.entities().create_entity();
    omega::set_entity_name(m_camera_entity, m_engine.components(), "Editor Camera");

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
    const auto world = editing_world();
    const CameraSelection selection = m_camera_viewport.camera();

    if (selection.entity == world.camera && selection.type == omega::CameraType::Perspective)
        return false;

    auto& components = world.components;

    bool valid = world.entities.is_alive(selection.entity);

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

    m_camera_viewport.set_camera({world.camera, omega::CameraType::Perspective});

    return true;
}

void Editor::update_selection_highlights()
{
    const auto world = editing_world();
    m_highlight_draw_list.clear();

    if (!m_highlight_settings.enabled)
        return;

    if (m_camera_viewport.is_immersive() || m_camera_viewport.render_camera() != m_camera_viewport.camera())
        return;

    const auto& rect = m_camera_viewport.rect();
    if (rect.size.x <= 0.0f || rect.size.y <= 0.0f)
        return;

    // Only entity selections generate world-space highlights
    const auto* entity = std::get_if<omega::Entity>(&m_selection.get());
    if (!entity)
        return;

    // Don't visualize the internal editor camera
    if (*entity == world.camera)
        return;

    if (!world.entities.is_alive(*entity))
        return;

    const CameraSelection camera = m_camera_viewport.camera();
    const omega::Matrix4 entity_world = world.transforms.get_world_matrix(*entity);
    const omega::CameraData camera_data = world.cameras.get_camera_data(camera.entity, camera.type);

    // Use the inverse of the actual rendering view matrix
    const omega::Matrix4 camera_world = omega::inverse(camera_data.view);
    const omega::Vector3 entity_position = omega::Vector3(entity_world[3]);
    const omega::Vector4 clip = camera_data.view_projection * omega::Vector4(entity_position, 1.0f);

    omega::Vector3 pixel_right{0.0f};
    omega::Vector3 pixel_up{0.0f};

    const float viewport_width = rect.size.x;
    const float viewport_height = rect.size.y;

    const float projection_x = std::abs(camera_data.projection[0][0]);
    const float projection_y = std::abs(camera_data.projection[1][1]);

    constexpr float epsilon = 1e-6f;

#if OMEGA_CLIP_DEPTH_ZERO_TO_ONE
    const float near_clip_z = 0.0f;
#else
    const float near_clip_z = -clip.w;
#endif // OMEGA_CLIP_DEPTH_ZERO_TO_ONE

    if (std::isfinite(clip.w) && std::isfinite(clip.z) && clip.w > epsilon && clip.z >= near_clip_z &&
        clip.z <= clip.w && viewport_width > 0.0f && viewport_height > 0.0f && projection_x > epsilon &&
        projection_y > epsilon)
    {
        const float pixel_scale_x = 2.0f * clip.w / (viewport_width * projection_x);
        const float pixel_scale_y = 2.0f * clip.w / (viewport_height * projection_y);

        pixel_right = omega::Vector3(camera_world[0]) * pixel_scale_x;
        pixel_up = omega::Vector3(camera_world[1]) * pixel_scale_y;
    }

    const ImVec4 color = visualization_colors::orange;

    ComponentHighlightContext context{.entity = *entity,
                                      .world_matrix = entity_world,
                                      .view_camera = camera.entity,
                                      .view_camera_type = camera.type,
                                      .view_position = omega::Vector3(camera_world[3]),
                                      .view_forward = omega::Vector3(-camera_world[2]),
                                      .view_pixel_right = pixel_right,
                                      .view_pixel_up = pixel_up,
                                      .draw = m_highlight_draw_list,
                                      .color = {color.x, color.y, color.z, color.w}};

    m_component_highlights.draw(*entity, world.components, context, m_highlight_settings);
}

void Editor::render_status_bar(const PanelBounds& bounds, bool input_blocked)
{
    const auto world = editing_world();
    auto& entities = world.entities;

    StatusBarData data;

    // Scene entity count
    data.entity_count = entities.entity_count();

    // Exclude internal cameras
    if (entities.is_alive(world.camera) && data.entity_count > 0)
    {
        --data.entity_count;
    }

    if (!m_in_prefab_mode && entities.is_alive(m_recording_panel.preview_entity()))
        --data.entity_count;

    // Selected object
    const Selection& selection = m_selection.get();

    if (const auto* entity = std::get_if<omega::Entity>(&selection))
    {
        if (entities.is_alive(*entity))
        {
            data.selected_object = omega::entity_display_name(*entity, world.components);
        }
    }
    else if (const auto* asset = std::get_if<omega::ErasedHandle>(&selection))
    {
        data.selected_object = m_asset_selection.display_name(*asset);
    }

    // Camera viewport dimensions
    data.viewport_size = m_camera_viewport.rect().size;

    // Frame rate
    data.fps = ImGui::GetIO().Framerate;

    const auto console_counts = m_console_panel.counts();
    data.console_warnings = console_counts.warnings;
    data.console_errors = console_counts.errors;

    m_status_bar.render(bounds, data, world.document, input_blocked, m_component_editors, m_render_feature_editors);
}

void Editor::update_editor_camera()
{
    const auto world = editing_world();
    omega::Entity selected_entity;

    if (const auto* entity = std::get_if<omega::Entity>(&m_selection.get()))
    {
        if (*entity != world.camera && world.entities.is_alive(*entity))
        {
            selected_entity = *entity;
        }
    }

    m_editor_camera_controller.update(ImGui::GetIO().DeltaTime, m_camera_viewport, m_editor_camera_controls, world,
                                      world.camera, selected_entity);
}

void Editor::cancel_camera_navigation()
{
    m_editor_camera_controller.cancel_navigation();
    m_engine.platform().window().set_cursor_captured(false);
}

void Editor::render_panels(const PanelBounds& work_area)
{
    // Assets
    m_assets_panel.render(work_area);

    const PanelBounds& bottom = m_bottom_slot.bounds();

    // Reserve the bottom panel's space
    PanelBounds remaining = work_area;

    remaining.height = std::clamp(bottom.y - work_area.y, 0.0f, work_area.height);

    // Hierarchy
    m_hierarchy_panel.render(remaining);

    // Validate any selection changes
    validate_selection();

    if (!std::holds_alternative<std::monostate>(m_selection.get()))
        m_inspect_pipeline = false;

    PanelContent* content = m_inspect_pipeline ? static_cast<PanelContent*>(&m_render_features_content)
                                               : static_cast<PanelContent*>(&m_inspector_content);
    m_inspector_panel.set_only_content(content);
    m_inspector_panel.render(remaining);
}

ViewportRect Editor::camera_viewport_area(const PanelBounds& work_area) const
{
    ViewportRect available{{work_area.x, work_area.y}, {work_area.width, work_area.height}};

    if (m_camera_viewport.is_workspace())
    {
        const PanelBounds& left = m_left_slot.bounds();
        const PanelBounds& right = m_right_slot.bounds();
        const PanelBounds& bottom = m_bottom_slot.bounds();

        const float x_min = left.x + left.width;
        const float x_max = right.x;
        const float y_min = work_area.y;
        const float y_max = bottom.y;

        available.position = {x_min, y_min};

        available.size = {std::max(0.0f, x_max - x_min), std::max(0.0f, y_max - y_min)};
    }

    return available;
}

void Editor::render_transform_gizmo()
{
    const auto world = editing_world();
    const CameraSelection selection = m_camera_viewport.camera();

    const omega::CameraData& camera_data = world.cameras.get_camera_data(selection.entity, selection.type);

    omega::Entity selected_entity;

    if (const auto* entity = std::get_if<omega::Entity>(&m_selection.get()))
    {
        if (*entity != world.camera && world.entities.is_alive(*entity))
        {
            selected_entity = *entity;
        }
    }

    m_transform_gizmo.render(m_camera_viewport, selected_entity, camera_data.view, camera_data.projection,
                             world.components, world.transforms, world.hierarchy,
                             m_editor_camera_controller.is_navigating(), world.document);
}

} // namespace omega_editor
