#ifndef OMEGA_EDITOR_RECORDING_PANEL_HPP
#define OMEGA_EDITOR_RECORDING_PANEL_HPP

#include <omega_editor/layout/camera_viewport.hpp>
#include <omega_editor/layout/panel_content.hpp>
#include <omega_editor/recording/camera_track.hpp>
#include <omega_editor/recording/video_encoder.hpp>
#include <omega_editor/recording/ffmpeg_tool.hpp>

#include <omega_editor/recording/live_video.hpp>

#include <array>
#include <chrono>

namespace omega
{

class Engine;

} // namespace omega

namespace omega_editor
{

class EditorPipeline;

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
    bool prepare_export_frame(EditorPipeline& pipeline);
    void finish_export_frame(EditorPipeline& pipeline);
    float export_frame_delta(float editor_delta) const;
    void update_live_recording();
    bool capture_cursor() const;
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
    void draw_export();
    bool draw_ffmpeg_controls();
    bool draw_capture_picker(bool has_timeline);
    void draw_export_settings(bool live);
    void draw_live_status();
    void choose_export_directory(bool live);
    std::filesystem::path export_destination(bool live) const;
    void start_export(bool live);
    void stop_live_recording();
    void cancel_live_recording();
    bool prepare_live_frame(EditorPipeline& pipeline);

    using Clock = std::chrono::steady_clock;

    enum class LiveState
    {
        Recording,
        Saving,
        Canceling
    };

    struct LiveJob
    {
        std::filesystem::path destination;
        VideoExtent output_extent;
        int fps;
        Clock::time_point start;
        std::optional<VideoExtent> source_extent;
        std::optional<VideoPixelFormat> source_format;
        std::optional<unsigned> last_slot;
        unsigned capture_slot = 0;
        bool include_cursor = true;
        LiveState state = LiveState::Recording;
        std::unique_ptr<LiveVideo> encoder;
    };

    std::optional<LiveJob> m_live;
    bool m_capture_editor = false;
    bool m_include_cursor = true;

    struct ExportJob
    {
        std::filesystem::path destination;
        VideoExtent output_extent;
        int fps;
        double start;
        unsigned frame_count;
        unsigned frame = 0;
        std::optional<VideoExtent> source_extent;
        std::unique_ptr<VideoEncoder> encoder;
    };

    FfmpegTool m_ffmpeg;
    std::optional<ExportJob> m_export;
    const EditorPipeline* m_export_pipeline = nullptr;
    bool m_export_pose_ready = false;
    std::array<char, 1024> m_export_path{};
    std::array<int, 2> m_export_size{1920, 1080};
    std::array<float, 2> m_export_range{};
    int m_export_fps = 60;
    std::string m_export_status;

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
