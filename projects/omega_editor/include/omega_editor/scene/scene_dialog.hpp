#ifndef OMEGA_EDITOR_SCENE_DIALOG_HPP
#define OMEGA_EDITOR_SCENE_DIALOG_HPP

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace omega_editor
{

enum class SceneDialogAction
{
    Cancel,
    Open,
    SaveAs,
    SaveChanges,
    DiscardChanges
};

struct SceneDialogResult
{
    SceneDialogAction action;
    std::filesystem::path path;
};

// Owns modal UI state; file and ECS operations are performed at safe frame boundaries
class SceneDialog
{
  public:
    void open_scene(const std::filesystem::path& project_root);
    void save_as(std::string name);
    void confirm_changes(std::string scene_name, bool scene_dirty, bool assets_dirty);
    void show_error(std::string error);

    bool active() const;
    std::optional<SceneDialogResult> render();

  private:
    enum class Mode
    {
        None,
        Open,
        SaveAs,
        Confirm,
        Error
    };
    void begin(Mode mode);
    const char* title() const;

    Mode m_mode = Mode::None;
    bool m_opening = false;
    bool m_scene_dirty = false;
    bool m_assets_dirty = false;
    std::string m_scene_name;
    std::string m_name;
    std::string m_error;
    std::vector<std::filesystem::path> m_scenes;
    std::optional<size_t> m_selected;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_SCENE_DIALOG_HPP
