#ifndef OMEGA_EDITOR_SETTINGS_HPP
#define OMEGA_EDITOR_SETTINGS_HPP

#include <omega_editor/camera/editor_camera_preferences.hpp>
#include <omega_editor/rendering/selection_highlight_settings.hpp>
#include <omega_graphics/assets/residency/asset_budget.hpp>

#include <filesystem>
#include <optional>

namespace omega_editor
{

enum class StartupMode
{
    ProjectLauncher,
    OpenLastProject
};

struct EditorWorkspacePreferences
{
    omega::AssetBudget asset_budget;
    EditorCameraPreferences camera;
    SelectionHighlightSettings highlights;
    bool generate_thumbnails = true;
    bool gizmo_snapping = false;
    float translation_snap = 0.5f;
    float rotation_snap = 15.0f;
    float scale_snap = 0.1f;
};

struct EditorSettings
{
    EditorWorkspacePreferences workspace;
    StartupMode startup_mode = StartupMode::ProjectLauncher;
    std::optional<std::filesystem::path> default_project_directory;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_SETTINGS_HPP
