#include <omega_editor/layout/action_icons.hpp>
#include <omega_editor/widgets/asset_icons.hpp>
#include <omega_editor/panels/asset_browser_panel.hpp>

#include <omega/core/filesystem/path.hpp>
#include <omega/engine/engine.hpp>
#include <omega_editor/asset_authoring/asset_authoring_registry.hpp>
#include <omega_editor/assets/rendered_thumbnail_cache.hpp>
#include <omega_editor/material_editor/material_editor_registry.hpp>
#include <omega_editor/panels/hierarchy_panel.hpp>
#include <omega_editor/widgets/asset_import.hpp>
#include <omega_editor/widgets/asset_toolbar.hpp>
#include <omega_editor/widgets/entity_drag_drop.hpp>
#include <omega_editor/widgets/icon_menu.hpp>
#include <omega_editor/widgets/icon_button.hpp>
#include <omega_graphics/rendering/asset_consumer.hpp>
#include <omega_editor/widgets/mesh_drag_drop.hpp>
#include <omega_editor/widgets/prefab_drag_drop.hpp>
#include <omega_editor/widgets/texture_drag_drop.hpp>

#include <imgui_internal.h>

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace omega_editor
{
namespace
{

struct SavedScene
{
};

constexpr char scene_payload[] = "OMEGA_SAVED_SCENE";
constexpr const char* all_columns[] = {"Asset Type", "Details", "Status"};
constexpr const char* scene_columns[] = {"Scene File"};
constexpr const char* material_columns[] = {"Material Type", "Scene", "Preview", "References"};
constexpr const char* mesh_columns[] = {"Vertices", "Indices", "Scene", "GPU", "CPU", "Preview", "References"};
constexpr const char* texture_columns[] = {"Dimensions", "Mips", "Scene", "GPU", "CPU", "Preview", "References"};
constexpr const char* prefab_columns[] = {"Entities", "Components", "References"};

} // namespace

AssetBrowserPanel::AssetBrowserPanel(omega::Engine& engine, const MaterialEditorRegistry& materials,
                                     EditorSelection& selection, omega::importing::AssetFileImporter& importer,
                                     HierarchyPanel& hierarchy, AssetAuthoringRegistry& authoring)
    : m_engine(engine),
      m_material_editors(materials),
      m_selection(selection),
      m_importer(importer),
      m_hierarchy(hierarchy)
{
    m_browser.set_authoring(authoring,
                            [this](std::type_index type)
                            {
                                const auto category = asset_type(Key{type});
                                return category == Type::All || category == Type::Scenes ? std::string_view{}
                                                                                         : type_name(category);
                            });
    m_browser.set_item_details([this](auto& item, bool tooltip) { describe_item(item, tooltip); });
    m_browser.set_item_actions(
        [this](Key key) { open_scene(key); },
        [this](Key key)
        {
            if (scene_path(key) && widgets::icon_menu_item("Open Scene", icons::draw_open_folder, m_scene_open_enabled))
                open_scene(key);
            render_move_menu(key);
        });
}

const char* AssetBrowserPanel::title() const
{
    return "Asset Browser";
}

void AssetBrowserPanel::set_thumbnail_caches(RenderedThumbnailCache& rendered, TextureThumbnailCache& textures)
{
    m_rendered = &rendered;
    m_textures = &textures;
}

AssetBrowserPanel::Type AssetBrowserPanel::asset_type(Key key) const
{
    if (key.type == typeid(SavedScene))
        return Type::Scenes;
    if (key.type == typeid(omega::MeshHandle))
        return Type::Meshes;
    if (key.type == typeid(omega::TextureHandle))
        return Type::Textures;
    if (key.type == typeid(omega::PrefabHandle))
        return Type::Prefabs;
    if (m_material_editors.find(key))
        return Type::Materials;
    return Type::All;
}

const char* AssetBrowserPanel::type_name(Type type)
{
    switch (type)
    {
    case Type::All:
        return "All Types";
    case Type::Scenes:
        return "Scenes";
    case Type::Materials:
        return "Materials";
    case Type::Meshes:
        return "Meshes";
    case Type::Textures:
        return "Textures";
    case Type::Prefabs:
        return "Prefabs";
    }
    return "";
}

bool AssetBrowserPanel::contains(Key key) const
{
    if (scene_path(key))
        return true;
    if (m_engine.project_assets().is_detached(key))
        return false;
    switch (asset_type(key))
    {
    case Type::Meshes:
        return m_engine.graphics().assets().metadata(omega::MeshHandle{key.index, key.generation});
    case Type::Textures:
        return m_engine.graphics().assets().metadata(omega::TextureHandle{key.index, key.generation});
    case Type::Prefabs:
        return m_engine.prefabs().is_valid({key.index, key.generation});
    case Type::Materials:
        return m_material_editors.find(key)->has(key, m_engine.graphics().assets());
    default:
        return false;
    }
}

bool AssetBrowserPanel::select(Key key)
{
    if (!contains(key))
        return false;

    m_folder = location(key);
    if (m_type != Type::All && m_type != asset_type(key))
        m_type = asset_type(key);
    m_filter = widgets::AssetFilter::All;
    m_browser.clear_search();
    m_selected_scene.reset();
    m_selection.select_asset(key);
    return true;
}

const AssetBrowserPanel::Path* AssetBrowserPanel::scene_path(Key key) const
{
    if (key.type == typeid(SavedScene) && key.index < m_scene_paths.size())
        return &m_scene_paths[key.index];
    return nullptr;
}

void AssetBrowserPanel::refresh_scenes()
{
    m_saved_scenes.clear();
    std::error_code error;
    const auto directory = m_project_root / "Scenes";
    auto iterator = std::filesystem::recursive_directory_iterator(
        directory, std::filesystem::directory_options::skip_permission_denied, error);
    const auto end = std::filesystem::recursive_directory_iterator{};
    while (!error && iterator != end)
    {
        const auto& entry = *iterator;
        std::error_code status_error;
        if (entry.path().extension() == ".scene" &&
            std::filesystem::is_regular_file(entry.symlink_status(status_error)))
        {
            note_saved_scene(entry.path().lexically_relative(m_project_root));
        }
        iterator.increment(error);
    }
}

void AssetBrowserPanel::note_saved_scene(Path relative)
{
    relative.make_preferred();
    const auto [id, added] = m_scene_ids.try_emplace(relative, static_cast<uint32_t>(m_scene_paths.size()));
    if (added)
        m_scene_paths.push_back(std::move(relative));

    const Key key{typeid(SavedScene), id->second, 0};
    if (std::ranges::find(m_saved_scenes, key) == m_saved_scenes.end())
        m_saved_scenes.push_back(key);
}

void AssetBrowserPanel::collect_scenes(Items& items) const
{
    for (const auto key : m_saved_scenes)
    {
        if (!in_folder(key))
            continue;

        widgets::AssetBrowserItem item{};
        item.key = key;
        item.name = omega::path_to_utf8(scene_path(key)->stem());
        item.show_handle = false;
        items.push_back(std::move(item));
    }
}

void AssetBrowserPanel::collect_items()
{
    m_items.clear();
    if (m_type == Type::All || m_type == Type::Scenes)
        collect_scenes(m_items);
    if (m_type == Type::All || m_type == Type::Materials)
        collect_materials(m_items);
    if (m_type == Type::All || m_type == Type::Meshes)
        collect_meshes(m_items);
    if (m_type == Type::All || m_type == Type::Textures)
        collect_textures(m_items);
    if (m_type == Type::All || m_type == Type::Prefabs)
        collect_prefabs(m_items);
}

bool AssetBrowserPanel::matches_filter(Key key, const omega::AssetInfo& info) const
{
    const bool uses_scene =
        m_filter == widgets::AssetFilter::SceneRequested || m_filter == widgets::AssetFilter::SceneUnused;
    const auto usage = uses_scene
                           ? m_engine.graphics().assets().consumer_usage(key, typeid(omega::DefaultAssetConsumer))
                           : omega::AssetConsumerUsage{};
    return widgets::matches_asset_filter(m_filter, info, usage);
}

void AssetBrowserPanel::describe_item(widgets::AssetBrowserItem& item, bool tooltip) const
{
    const auto type = asset_type(item.key);
    const bool columns = tooltip || (m_type != Type::All && m_browser.is_list_view());
    item.has_context = type == Type::Scenes || m_engine.project_assets().registry().find_id(item.key);
    switch (type)
    {
    case Type::Scenes:
        item.icon = icons::draw_entity;
        item.detail_columns = scene_columns;
        item.subtitle = "Scene";
        item.detail = omega::path_to_utf8(scene_path(item.key)->lexically_relative("Scenes"));
        item.status_color = ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled);
        if (columns)
            item.cells = {{omega::path_to_utf8(*scene_path(item.key))}};
        break;
    case Type::Materials:
        item.icon = icons::draw_material_asset;
        item.detail_columns = material_columns;
        describe_material(item, columns);
        break;
    case Type::Meshes:
        item.icon = icons::draw_mesh_asset;
        item.detail_columns = mesh_columns;
        describe_mesh(item, columns);
        break;
    case Type::Textures:
        item.icon = icons::draw_texture_asset;
        item.detail_columns = texture_columns;
        describe_texture(item, columns);
        break;
    case Type::Prefabs:
        item.icon = icons::draw_prefab;
        item.detail_columns = prefab_columns;
        describe_prefab(item, columns);
        break;
    case Type::All:
        break;
    }
    if (m_type == Type::All && m_browser.is_list_view() && !tooltip)
        item.summary_cells = {{type_name(type)}, {item.subtitle}, {item.detail, item.status_color}};
}

bool AssetBrowserPanel::in_folder(Key key) const
{
    return !m_engine.project_assets().is_detached(key) && location(key) == m_folder;
}

void AssetBrowserPanel::render()
{
    ImGui::PushID(this);
    render_folder_dialog();
    if (!m_error.empty())
        ImGui::OpenPopup("Asset Browser Operation Failed");
    if (ImGui::BeginPopupModal("Asset Browser Operation Failed", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
    {
        ImGui::TextWrapped("%s", m_error.c_str());
        if (ImGui::Button("OK"))
        {
            m_error.clear();
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    render_folders();
    ImGui::SameLine();
    if (ImGui::BeginChild("Browser"))
    {
        m_browser.render_toolbar();
        constexpr float type_width = 128.0f;
        widgets::asset_toolbar_same_line(type_width);
        ImGui::SetNextItemWidth(type_width);
        if (ImGui::BeginCombo("##AssetType", type_name(m_type)))
        {
            for (const auto type :
                 {Type::All, Type::Scenes, Type::Materials, Type::Meshes, Type::Textures, Type::Prefabs})
            {
                if (ImGui::Selectable(type_name(type), m_type == type))
                {
                    m_type = type;
                    m_filter = widgets::AssetFilter::All;
                }
                if (m_type == type)
                    ImGui::SetItemDefaultFocus();
            }
            ImGui::EndCombo();
        }

        if (m_type == Type::Meshes || m_type == Type::Textures || m_type == Type::Materials)
        {
            widgets::asset_toolbar_same_line(widgets::asset_filter_width);
            widgets::edit_asset_filter(m_filter, m_type != Type::Materials);
        }
        if (m_type == Type::All || m_type == Type::Scenes)
        {
            widgets::asset_toolbar_same_line(ImGui::GetFrameHeight());
            if (widgets::icon_button("##RefreshScenes", icons::draw_reset, "Refresh scene files"))
                refresh_scenes();
        }
        render_texture_layer();
        constexpr const char* thumbnails_label = "Generate thumbnails";
        const float checkbox_width =
            ImGui::GetFrameHeight() + ImGui::GetStyle().ItemInnerSpacing.x + ImGui::CalcTextSize(thumbnails_label).x;
        widgets::asset_toolbar_same_line(checkbox_width);
        ImGui::Checkbox(thumbnails_label, &m_generate_thumbnails);
        widgets::asset_info_button([this] { render_overview(); });

        if (const auto authored = m_browser.take_authored_asset())
            select_authored(*authored, m_folder);

        widgets::AssetBrowserColumns columns = all_columns;
        switch (m_type)
        {
        case Type::Scenes:
            columns = scene_columns;
            break;
        case Type::Materials:
            columns = material_columns;
            break;
        case Type::Meshes:
            columns = mesh_columns;
            break;
        case Type::Textures:
            columns = texture_columns;
            break;
        case Type::Prefabs:
            columns = prefab_columns;
            break;
        case Type::All:
            break;
        }

        const auto origin = ImGui::GetCursorScreenPos();
        const auto size = ImGui::GetContentRegionAvail();
        collect_items();
        auto selected = std::holds_alternative<std::monostate>(m_selection.get()) ? m_selected_scene : std::nullopt;
        if (const auto* asset = m_selection.asset())
            selected = *asset;
        const auto result = m_browser.render(
            m_items, columns, selected,
            [this](const widgets::AssetBrowserItem& item) -> widgets::AssetPreview
            {
                if (const auto* editor = m_material_editors.find(item.key); editor && editor->preview)
                {
                    if (const auto preview = editor->preview(item.key, m_engine.graphics().assets()))
                    {
                        if (preview->texture.is_valid())
                            return {texture_thumbnail(preview->texture), preview->color};

                        if (const auto rendered = thumbnail(item.key))
                            return {rendered, std::nullopt};

                        return {std::nullopt, preview->color};
                    }
                }
                return {thumbnail(item.key), std::nullopt};
            },
            [this](Key key) { begin_asset_drag(key); });
        if (const auto authored = m_browser.take_authored_asset())
            select_authored(*authored, m_folder);
        else if (result && result != selected)
        {
            if (scene_path(*result))
            {
                m_selection.clear();
                m_selected_scene = result;
            }
            else
            {
                m_selected_scene.reset();
                m_selection.select_asset(*result);
            }
        }
        render_entity_drop(origin, size);
    }
    ImGui::EndChild();
    ImGui::PopID();
}

void AssetBrowserPanel::render_overview()
{
    if (m_type == Type::All || m_type == Type::Scenes)
    {
        ImGui::Text("Saved scenes: %zu", m_saved_scenes.size());
    }

    const auto stats = [this](Type type, auto render, std::type_index handle_type)
    {
        if (m_type != Type::All && m_type != type)
            return;
        if (m_type == Type::All)
            ImGui::Separator();
        (this->*render)();
        const auto extensions = m_importer.supported_extensions(handle_type);
        if (!extensions.empty())
            widgets::render_asset_import_hint(extensions);
    };
    stats(Type::Materials, &AssetBrowserPanel::render_material_overview, typeid(void));
    stats(Type::Meshes, &AssetBrowserPanel::render_mesh_overview, typeid(omega::MeshHandle));
    stats(Type::Textures, &AssetBrowserPanel::render_texture_overview, typeid(omega::TextureHandle));
    stats(Type::Prefabs, &AssetBrowserPanel::render_prefab_overview, typeid(omega::PrefabHandle));
}

std::optional<ImTextureID> AssetBrowserPanel::thumbnail(Key key)
{
    switch (asset_type(key))
    {
    case Type::Meshes:
        return mesh_thumbnail({key.index, key.generation});
    case Type::Textures:
    {
        const omega::TextureHandle texture{key.index, key.generation};
        const auto layer = m_selection.asset<omega::TextureHandle>() == texture ? m_preview_layer : 0;
        return texture_thumbnail(texture, static_cast<uint32_t>(layer));
    }
    case Type::Materials:
        return material_thumbnail(key);
    case Type::Prefabs:
        return m_rendered ? m_rendered->get_thumbnail(key) : std::nullopt;
    default:
        return std::nullopt;
    }
}

void AssetBrowserPanel::begin_asset_drag(Key key)
{
    switch (asset_type(key))
    {
    case Type::Meshes:
        widgets::begin_mesh_drag({key.index, key.generation});
        break;
    case Type::Textures:
        widgets::begin_texture_drag({key.index, key.generation});
        break;
    case Type::Materials:
        m_material_editors.begin_drag(key);
        break;
    case Type::Prefabs:
        if (const auto* prefab = m_engine.prefabs().get({key.index, key.generation}))
            widgets::begin_prefab_drag({key.index, key.generation}, *prefab);
        break;
    case Type::Scenes:
        if (ImGui::BeginDragDropSource())
        {
            ImGui::SetDragDropPayload(scene_payload, &key.index, sizeof(key.index));
            ImGui::TextUnformatted(omega::path_to_utf8(scene_path(key)->stem()).c_str());
            ImGui::EndDragDropSource();
        }
        break;
    case Type::All:
        break;
    }
}

void AssetBrowserPanel::open_scene(Key key)
{
    if (const auto* path = scene_path(key); path && m_scene_open_enabled)
        m_scene_request = *path;
}

std::optional<AssetBrowserPanel::Path> AssetBrowserPanel::take_scene_request()
{
    return std::exchange(m_scene_request, std::nullopt);
}

void AssetBrowserPanel::import_file(const Path& path)
{
    std::type_index type = typeid(void);
    if (m_type == Type::Meshes)
        type = typeid(omega::MeshHandle);
    else if (m_type == Type::Textures)
        type = typeid(omega::TextureHandle);
    else if (m_type == Type::Prefabs)
        type = typeid(omega::PrefabHandle);

    if (!m_importer.supports(type, path))
    {
        // Model imports include the full prefab unless the mesh filter requests mesh-only import
        for (const auto candidate :
             {std::type_index(typeid(omega::PrefabHandle)), std::type_index(typeid(omega::TextureHandle)),
              std::type_index(typeid(omega::MeshHandle))})
        {
            if (m_importer.supports(candidate, path))
            {
                type = candidate;
                break;
            }
        }
    }
    if (!m_importer.supports(type, path))
        throw std::runtime_error("Unsupported asset file type");

    const auto folder = m_folder;
    const auto imported = m_importer.import(type, path);
    if (!imported.empty())
    {
        select(imported.back());
        if (!folder.empty())
        {
            move_assets(imported, folder);
            m_folder = folder;
        }
    }
}

void AssetBrowserPanel::render_entity_drop(const ImVec2& origin, const ImVec2& size)
{
    const auto entity = widgets::dragged_entity(ImGui::GetDragDropPayload());
    const ImRect area{origin, {origin.x + size.x, origin.y + size.y}};
    if (!entity || !m_hierarchy.can_create_prefab(*entity) ||
        !ImGui::BeginDragDropTargetCustom(area, ImGui::GetID("CreatePrefabDrop")))
        return;

    const auto* payload = ImGui::AcceptDragDropPayload(widgets::entity_payload_type);
    const bool delivered = payload && payload->IsDelivery();
    ImGui::EndDragDropTarget();
    if (delivered)
    {
        const auto folder = m_folder;
        if (const auto prefab = m_hierarchy.create_prefab(*entity))
            select_authored(widgets::asset_browser_key(*prefab), folder);
    }
}

void AssetBrowserPanel::select_authored(Key key, const Path& folder)
{
    try
    {
        if (!folder.empty())
            move_assets(std::span(&key, 1), folder);
    }
    catch (const std::exception& error)
    {
        m_error = error.what();
    }
    select(key);
}

} // namespace omega_editor
