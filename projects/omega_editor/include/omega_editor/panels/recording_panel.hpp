#ifndef OMEGA_EDITOR_RECORDING_PANEL_HPP
#define OMEGA_EDITOR_RECORDING_PANEL_HPP

#include <omega_editor/layout/camera_viewport.hpp>
#include <omega_editor/layout/panel_content.hpp>
#include <omega_editor/recording/camera_track.hpp>

namespace omega
{

class Engine;

} // namespace omega

namespace omega_editor
{

class RecordingPanel : public PanelContent
{
  public:
    RecordingPanel(omega::Engine& engine, SceneDocument& document, const CameraViewport& viewport,
                   const omega::Entity& editor_camera);
    ~RecordingPanel() override;

    const char* title() const override;
    void render() override;

    void initialize();
    void begin_frame(bool scene_mode, bool input_blocked);
    std::optional<CameraSelection> update_preview();
    omega::Entity preview_entity() const { return m_preview_entity; }

  private:
    void load_track();
    bool commit_edit(const char* label, CameraTrack next);
    void apply_track(const CameraTrack& track);
    std::optional<CameraSelection> recording_camera() const;
    void draw_camera_picker(std::optional<CameraSelection> camera);
    void draw_timeline();
    void draw_key_editor();
    void add_key(CameraSelection camera);
    void cancel_key_drag();
    void stop_preview();

    omega::Engine& m_engine;
    SceneDocument& m_document;
    const CameraViewport& m_viewport;
    const omega::Entity& m_editor_camera;
    omega::Entity m_preview_entity;

    std::filesystem::path m_track_path;
    CameraTrack m_track;
    std::optional<float> m_selected_key;
    std::optional<float> m_drag_start;
    std::optional<CameraPose> m_pose_draft;
    float m_playhead = 0.0f;
    bool m_preview = false;
    bool m_playing = false;
    bool m_drawn = false;
    bool m_scene_mode = true;
    bool m_input_blocked = false;
    bool m_load_failed = false;
    std::string m_error;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_RECORDING_PANEL_HPP
