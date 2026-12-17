#include <omega_editor/scene/scene_dialog.hpp>

#include <omega/core/filesystem/path.hpp>

#include <imgui.h>
#include <imgui_stdlib.h>

#include <algorithm>
#include <cfloat>
#include <stdexcept>
#include <utility>

namespace omega_editor
{

void SceneDialog::begin(Mode mode)
{
    m_mode = mode;
    m_opening = true;
    m_error.clear();
}

void SceneDialog::open_scene(const std::filesystem::path& project_root)
{
    m_scenes.clear();
    m_selected.reset();
    const auto directory = project_root / "Scenes";
    if (std::filesystem::is_directory(directory))
    {
        for (const auto& entry : std::filesystem::recursive_directory_iterator(directory))
        {
            if (entry.is_regular_file() && !entry.is_symlink() && entry.path().extension() == ".scene")
                m_scenes.push_back(entry.path().lexically_relative(project_root));
        }
    }

    std::sort(m_scenes.begin(), m_scenes.end());
    begin(Mode::Open);
}

void SceneDialog::save_as(std::string name)
{
    m_name = std::move(name);
    begin(Mode::SaveAs);
}

void SceneDialog::confirm_changes(bool leaving_project)
{
    m_leaving_project = leaving_project;
    begin(Mode::Confirm);
}

void SceneDialog::show_error(std::string error)
{
    begin(Mode::Error);
    m_error = std::move(error);
}

bool SceneDialog::active() const
{
    return m_mode != Mode::None;
}

const char* SceneDialog::title() const
{
    switch (m_mode)
    {
    case Mode::Open:
        return "Open Scene";
    case Mode::SaveAs:
        return "Save Scene As";
    case Mode::Confirm:
        return "Unsaved Changes";
    case Mode::Error:
        return "Scene Operation Failed";
    default:
        return "";
    }
}

std::optional<SceneDialogResult> SceneDialog::render()
{
    if (!active())
        return std::nullopt;

    const bool opening = std::exchange(m_opening, false);
    if (opening)
        ImGui::OpenPopup(title());

    const auto* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(viewport->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSizeConstraints(ImVec2(440.0f, 0.0f), ImVec2(440.0f, FLT_MAX));

    std::optional<SceneDialogResult> result;
    bool open = true;
    if (ImGui::BeginPopupModal(title(), &open, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoResize))
    {
        switch (m_mode)
        {
        case Mode::Open:
        {
            if (ImGui::BeginChild("##Scenes", ImVec2(0.0f, 200.0f), ImGuiChildFlags_Borders))
            {
                if (m_scenes.empty())
                    ImGui::TextDisabled("No saved scenes");

                for (size_t i = 0; i < m_scenes.size(); ++i)
                {
                    ImGui::PushID(static_cast<int>(i));
                    const auto name = omega::path_to_utf8(m_scenes[i].lexically_relative("Scenes"));
                    if (ImGui::Selectable(name.c_str(), m_selected == i, ImGuiSelectableFlags_AllowDoubleClick))
                    {
                        m_selected = i;
                        if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
                            result = SceneDialogResult{SceneDialogAction::Open, m_scenes[i]};
                    }
                    ImGui::PopID();
                }
            }
            ImGui::EndChild();
            ImGui::BeginDisabled(!m_selected);
            if (ImGui::Button("Open", ImVec2(100.0f, 0.0f)) && m_selected)
                result = SceneDialogResult{SceneDialogAction::Open, m_scenes[*m_selected]};
            ImGui::EndDisabled();
            ImGui::SameLine();
            break;
        }
        case Mode::SaveAs:
        {
            ImGui::TextUnformatted("Scene name");
            ImGui::SetNextItemWidth(-FLT_MIN);
            if (opening)
                ImGui::SetKeyboardFocusHere();
            const bool enter = ImGui::InputText("##SceneName", &m_name, ImGuiInputTextFlags_EnterReturnsTrue);
            if (!m_error.empty())
                ImGui::TextWrapped("%s", m_error.c_str());

            if (ImGui::Button("Save", ImVec2(100.0f, 0.0f)) || enter)
            {
                try
                {
                    omega::validate_portable_filename(m_name);
                    auto name = omega::path_from_utf8(m_name);
                    if (name.extension() != ".scene")
                        name += ".scene";
                    omega::validate_portable_filename(omega::path_to_utf8(name));
                    result = SceneDialogResult{SceneDialogAction::SaveAs, std::filesystem::path("Scenes") / name};
                }
                catch (const std::exception& error)
                {
                    m_error = error.what();
                }
            }
            ImGui::SameLine();
            break;
        }
        case Mode::Confirm:
            ImGui::TextWrapped(
                m_leaving_project
                    ? "Save changes to the current scene and project assets before leaving?"
                    : "Save the current scene before opening another? Project asset edits remain in memory until saved.");
            ImGui::Spacing();
            if (ImGui::Button("Save", ImVec2(100.0f, 0.0f)))
                result = SceneDialogResult{SceneDialogAction::SaveChanges, {}};
            ImGui::SameLine();
            if (ImGui::Button("Discard", ImVec2(100.0f, 0.0f)))
                result = SceneDialogResult{SceneDialogAction::DiscardChanges, {}};
            ImGui::SameLine();
            break;
        case Mode::Error:
            ImGui::TextWrapped("%s", m_error.c_str());
            break;
        case Mode::None:
            break;
        }

        if (ImGui::Button(m_mode == Mode::Error ? "OK" : "Cancel", ImVec2(100.0f, 0.0f)))
            result = SceneDialogResult{SceneDialogAction::Cancel, {}};

        if (result)
            ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }

    if (!open && !result)
        result = SceneDialogResult{SceneDialogAction::Cancel, {}};

    if (result)
        m_mode = Mode::None;

    return result;
}

} // namespace omega_editor
