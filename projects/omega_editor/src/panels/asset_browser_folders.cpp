#include <omega_editor/layout/action_icons.hpp>
#include <omega_editor/panels/asset_browser_panel.hpp>

#include <omega/core/filesystem/atomic_file_writer.hpp>
#include <omega/core/filesystem/file_io.hpp>
#include <omega/core/filesystem/path.hpp>
#include <omega/engine/engine.hpp>
#include <omega_editor/widgets/icon_button.hpp>
#include <omega_editor/widgets/icon_menu.hpp>
#include <omega_editor/widgets/primary_button.hpp>
#include <omega_project/project.hpp>

#include <imgui_stdlib.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <iterator>
#include <stdexcept>
#include <utility>

namespace omega_editor
{
namespace
{

bool valid_folder(const std::filesystem::path& path)
{
    if (path.empty() || path.has_root_path())
        return false;
    for (const auto& part : path)
        omega::validate_portable_filename(omega::path_to_utf8(part));
    return true;
}

std::filesystem::path child_path(const std::filesystem::path& parent, const std::filesystem::path& child)
{
    return parent.empty() ? child : parent / child;
}

std::filesystem::path replace_folder(const std::filesystem::path& path, const std::filesystem::path& from,
                                     const std::filesystem::path& to)
{
    const auto [head, suffix] = std::mismatch(from.begin(), from.end(), path.begin(), path.end());
    if (head != from.end())
        return path;

    auto result = to;
    for (auto part = suffix; part != path.end(); ++part)
        result = child_path(result, *part);
    return result;
}

const char* folder_label(const std::filesystem::path& path, std::string& name)
{
    if (path.empty())
        return "Project Assets";
    name = omega::path_to_utf8(path.filename());
    return name.c_str();
}

} // namespace

void AssetBrowserPanel::open_project(const omega::Project& project)
{
    m_project_root = project.root_directory();
    m_folder_file = project.editor_directory() / "asset_browser.json";
    refresh_scenes();

    try
    {
        if (!std::filesystem::exists(m_folder_file))
            return;

        const auto json = nlohmann::json::parse(omega::read_text_file(m_folder_file, 16 * 1024 * 1024));
        Folders folders;
        for (const auto& name : json.at("folders").get<std::vector<std::string>>())
        {
            auto path = omega::path_from_utf8(name).make_preferred();
            if (!valid_folder(path))
                throw std::runtime_error("Invalid asset browser folder");
            for (; !path.empty(); path = path.parent_path())
                folders.insert(path);
        }

        Locations locations;
        for (const auto& [key, name] : json.at("locations").get<std::map<std::string, std::string>>())
        {
            auto folder = omega::path_from_utf8(name).make_preferred();
            if (folders.contains(folder))
                locations.emplace(key, std::move(folder));
        }
        m_folders = std::move(folders);
        m_locations = std::move(locations);
    }
    catch (const std::exception& error)
    {
        m_error = error.what();
    }
}

std::optional<std::string> AssetBrowserPanel::storage_key(Key key) const
{
    if (const auto* path = scene_path(key))
        return "scene:" + omega::path_to_utf8(*path);
    if (const auto* id = m_engine.project_assets().registry().find_id(key))
        return "asset:" + *id;
    return std::nullopt;
}

AssetBrowserPanel::Path AssetBrowserPanel::location(Key key) const
{
    if (m_locations.empty())
        return {};
    if (const auto id = storage_key(key))
    {
        const auto it = m_locations.find(*id);
        if (it != m_locations.end())
            return it->second;
    }
    return {};
}

void AssetBrowserPanel::render_folders()
{
    const float width = std::min(172.0f, ImGui::GetContentRegionAvail().x * 0.35f);
    if (ImGui::BeginChild("AssetFolders", {width, 0}, ImGuiChildFlags_Borders))
    {
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted("Folders");
        ImGui::SameLine();
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() +
                             std::max(0.0f, ImGui::GetContentRegionAvail().x - ImGui::GetFrameHeight()));
        if (widgets::icon_button("##NewFolder", icons::draw_plus, "New folder"))
        {
            m_edit_folder = m_folder;
            m_rename_folder = false;
            m_folder_name.clear();
            m_folder_error.clear();
            m_open_folder_dialog = true;
        }

        render_folder_row({});
        for (const auto& folder : m_folders)
            render_folder_row(folder);
    }
    ImGui::EndChild();

    if (auto folder = std::exchange(m_remove_folder, std::nullopt))
        remove_folder(*folder);
}

void AssetBrowserPanel::render_folder_row(const Path& folder)
{
    const auto id = omega::path_to_utf8(folder);
    ImGui::PushID(id.c_str());
    const auto depth = static_cast<float>(std::distance(folder.begin(), folder.end()));
    const float indent =
        std::min(depth * ImGui::GetStyle().IndentSpacing * 0.65f, ImGui::GetContentRegionAvail().x * 0.5f);
    if (indent > 0.0f)
        ImGui::Indent(indent);
    std::string name;
    if (ImGui::Selectable(folder_label(folder, name), m_folder == folder))
        m_folder = folder;
    if (!folder.empty())
        ImGui::SetItemTooltip("%s", id.c_str());

    const auto key = m_browser.dragged_asset();
    const auto* payload = ImGui::GetDragDropPayload();
    if (key && payload && location(*key) != folder && ImGui::BeginDragDropTarget())
    {
        if (const auto* accepted = ImGui::AcceptDragDropPayload(payload->DataType); accepted && accepted->IsDelivery())
        {
            move_asset(*key, folder);
        }
        ImGui::EndDragDropTarget();
    }

    if (!folder.empty() && ImGui::BeginPopupContextItem("FolderActions"))
    {
        if (widgets::icon_menu_item("Rename Folder...", icons::draw_rename))
        {
            m_edit_folder = folder;
            m_rename_folder = true;
            m_folder_name = name;
            m_folder_error.clear();
            m_open_folder_dialog = true;
        }
        const bool has_children =
            std::ranges::any_of(m_folders, [&](const auto& candidate) { return candidate.parent_path() == folder; });
        if (widgets::icon_menu_item("Remove Folder", icons::draw_delete, !has_children))
            m_remove_folder = folder;
        ImGui::SetItemTooltip("Assets in this folder move to its parent");
        ImGui::EndPopup();
    }
    if (indent > 0.0f)
        ImGui::Unindent(indent);
    ImGui::PopID();
}

void AssetBrowserPanel::render_folder_dialog()
{
    constexpr auto label = "Asset Folder";
    if (std::exchange(m_open_folder_dialog, false))
        ImGui::OpenPopup(label);
    if (!ImGui::BeginPopupModal(label, nullptr, ImGuiWindowFlags_AlwaysAutoResize))
        return;

    ImGui::TextUnformatted(m_rename_folder ? "Rename Folder" : "New Folder");
    ImGui::SetNextItemWidth(300.0f);
    if (ImGui::IsWindowAppearing())
        ImGui::SetKeyboardFocusHere();
    const bool enter = ImGui::InputText("##FolderName", &m_folder_name,
                                        ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_AutoSelectAll);
    if (!m_folder_error.empty())
        ImGui::TextWrapped("%s", m_folder_error.c_str());
    if (widgets::primary_button(m_rename_folder ? "Rename" : "Create", {100, 0}) || enter)
    {
        try
        {
            edit_folder(m_folder_name);
            m_edit_folder.reset();
            ImGui::CloseCurrentPopup();
        }
        catch (const std::exception& error)
        {
            m_folder_error = error.what();
        }
    }
    ImGui::SameLine();
    if (ImGui::Button("Cancel", {100, 0}))
    {
        m_edit_folder.reset();
        ImGui::CloseCurrentPopup();
    }
    ImGui::EndPopup();
}

void AssetBrowserPanel::render_move_menu(Key key)
{
    if (!storage_key(key) || !widgets::begin_icon_menu("Move to Folder", icons::draw_open_folder))
        return;

    const auto current = location(key);
    if (ImGui::MenuItem("Project Assets", nullptr, false, !current.empty()))
        move_asset(key, {});
    for (const auto& folder : m_folders)
    {
        const auto name = omega::path_to_utf8(folder);
        if (ImGui::MenuItem(name.c_str(), nullptr, false, folder != current))
            move_asset(key, folder);
    }
    ImGui::EndMenu();
}

void AssetBrowserPanel::move_asset(Key key, const Path& folder)
{
    try
    {
        move_assets(std::span(&key, 1), folder);
    }
    catch (const std::exception& error)
    {
        m_error = error.what();
    }
}

void AssetBrowserPanel::move_assets(std::span<const Key> keys, const Path& folder)
{
    auto locations = m_locations;
    for (const auto key : keys)
    {
        if (const auto id = storage_key(key))
        {
            if (folder.empty())
                locations.erase(*id);
            else
                locations.insert_or_assign(*id, folder);
        }
    }
    if (locations != m_locations)
        save_folders(m_folders, std::move(locations));
}

void AssetBrowserPanel::edit_folder(const std::string& name)
{
    omega::validate_portable_filename(name);
    const auto& edited = *m_edit_folder;
    const auto parent = m_rename_folder ? edited.parent_path() : edited;
    const auto folder = child_path(parent, omega::path_from_utf8(name));
    if (m_rename_folder && folder == edited)
        return;
    if (m_folders.contains(folder))
        throw std::runtime_error("A folder with that name already exists");

    Folders folders;
    Locations locations = m_locations;
    if (m_rename_folder)
    {
        for (const auto& existing : m_folders)
            folders.insert(replace_folder(existing, edited, folder));
        for (auto& [id, existing] : locations)
            existing = replace_folder(existing, edited, folder);
    }
    else
    {
        folders = m_folders;
        folders.insert(folder);
    }
    save_folders(std::move(folders), std::move(locations));
    m_folder = folder;
}

void AssetBrowserPanel::remove_folder(const Path& folder)
{
    auto folders = m_folders;
    folders.erase(folder);
    auto locations = m_locations;
    const auto parent = folder.parent_path();
    for (auto& [id, location] : locations)
        if (location == folder)
            location = parent;
    std::erase_if(locations, [](const auto& item) { return item.second.empty(); });

    try
    {
        save_folders(std::move(folders), std::move(locations));
        if (m_folder == folder)
            m_folder = parent;
    }
    catch (const std::exception& error)
    {
        m_error = error.what();
    }
}

void AssetBrowserPanel::save_folders(Folders folders, Locations locations)
{
    nlohmann::json json = {{"folders", nlohmann::json::array()}, {"locations", nlohmann::json::object()}};
    for (const auto& folder : folders)
        json["folders"].push_back(omega::path_to_utf8(folder));
    for (const auto& [id, folder] : locations)
        json["locations"][id] = omega::path_to_utf8(folder);

    std::filesystem::create_directories(m_folder_file.parent_path());
    omega::AtomicFileWriter writer(m_folder_file);
    writer.stream() << json.dump(2) << '\n';
    writer.commit();
    if (m_folders != folders)
        m_folders = std::move(folders);
    m_locations = std::move(locations);
}

} // namespace omega_editor
