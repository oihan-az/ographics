#include <omega_editor/layout/action_icons.hpp>
#include <omega_editor/scene/scene_dialog.hpp>

#include <omega/core/filesystem/path.hpp>
#include <omega_editor/icons/icons.hpp>
#include <omega_editor/ui/fonts.hpp>
#include <omega_editor/ui/semantic_colors.hpp>
#include <omega_editor/widgets/primary_button.hpp>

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

void SceneDialog::confirm_changes(std::string scene_name, bool scene_dirty, bool assets_dirty)
{
    m_scene_name = std::move(scene_name);
    m_scene_dirty = scene_dirty;
    m_assets_dirty = assets_dirty;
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
    const float width = m_mode == Mode::Confirm ? 480.0f : 440.0f;
    ImGui::SetNextWindowSizeConstraints(ImVec2(width, 0.0f), ImVec2(width, FLT_MAX));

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
        {
            const auto warning = ImGui::GetColorU32(semantic_colors::warning);
            const float icon_size = 30.0f;
            icons::draw_warning(ImGui::GetWindowDrawList(), ImGui::GetCursorScreenPos(), icon_size, warning);
            ImGui::Dummy(ImVec2(icon_size, icon_size));
            ImGui::SameLine(0.0f, 12.0f);
            ImGui::BeginGroup();
            {
                fonts::ScopedFont font(fonts::semibold());
                ImGui::TextUnformatted("Save your changes?");
            }
            ImGui::TextDisabled("The following changes have not been saved.");
            ImGui::EndGroup();
            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            const auto row = [&](icons::DrawIcon icon, const char* category, const char* name)
            {
                const float size = 22.0f;
                icon(ImGui::GetWindowDrawList(), ImGui::GetCursorScreenPos(), size,
                     ImGui::GetColorU32(ImGuiCol_TextDisabled));
                ImGui::Dummy(ImVec2(size, size));
                ImGui::SameLine(0.0f, 12.0f);
                ImGui::BeginGroup();
                {
                    fonts::ScopedFont font(fonts::medium());
                    ImGui::TextWrapped("%s", name);
                }
                ImGui::TextDisabled("%s", category);
                ImGui::EndGroup();
                ImGui::TextColored(semantic_colors::warning, "Unsaved");
                ImGui::Spacing();
            };
            if (m_scene_dirty)
                row(icons::draw_entity, "Scene", m_scene_name.c_str());
            if (m_assets_dirty)
                row(icons::draw_open_folder, "Assets", "Project Assets");

            ImGui::Separator();
            ImGui::Spacing();
            ImGui::TextWrapped("Discarding will permanently lose the changes listed above.");
            ImGui::Spacing();
            const float button_width = 116.0f;
            const float total = 3.0f * button_width + 2.0f * ImGui::GetStyle().ItemSpacing.x;
            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + std::max(0.0f, ImGui::GetContentRegionAvail().x - total));
            if (ImGui::Button("Cancel", ImVec2(button_width, 0.0f)))
                result = SceneDialogResult{SceneDialogAction::Cancel, {}};
            ImGui::SameLine();
            if (ImGui::Button("Discard", ImVec2(button_width, 0.0f)))
                result = SceneDialogResult{SceneDialogAction::DiscardChanges, {}};
            ImGui::SameLine();
            if (widgets::primary_button(m_scene_dirty && m_assets_dirty ? "Save All" : "Save",
                                        ImVec2(button_width, 0.0f)))
                result = SceneDialogResult{SceneDialogAction::SaveChanges, {}};
            break;
        }
        case Mode::Error:
            ImGui::TextWrapped("%s", m_error.c_str());
            break;
        case Mode::None:
            break;
        }

        if (m_mode != Mode::Confirm && ImGui::Button(m_mode == Mode::Error ? "OK" : "Cancel", ImVec2(100.0f, 0.0f)))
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
