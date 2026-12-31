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
#include <future>

namespace omega
{

class Engine;

} // namespace omega

namespace omega_editor
{

class EditorPipeline;
enum class RecordingSource;

class RecordingPanel : public PanelContent
{
  public:
    RecordingPanel(omega::Engine& engine, SceneDocument& document, const CameraViewport& viewport,
                   const omega::Entity& editor_camera);
    ~RecordingPanel() override;

    const char* title() const override;
    void render() override;

    void initialize();
    void begin_frame(bool scene_mode, bool input_blocked, EditorPipeline* pipeline);
    void fit_native_viewport(ViewportRect& available) const;
    bool preview_camera_changed() const { return m_preview_changed; }
    bool follows_viewport() const { return m_follows_viewport; }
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
    bool valid_camera(CameraSelection camera) const;
    void draw_camera_picker(std::optional<CameraSelection> camera);
    void draw_timeline();
    void draw_key_editor();
    void add_key(CameraSelection camera);
    void cancel_key_drag();
    void stop_preview();
    void draw_export();
    void draw_track_controls();
    void draw_resolution();
    VideoExtent output_extent() const;
    VideoExtent display_extent(VideoExtent buffer) const;
    VideoExtent render_extent() const;
    std::optional<CameraSelection> preview_camera(CameraSelection camera, CameraPose pose, VideoExtent target);
    void draw_output_fields();
    void start_image();
    void finish_image(EditorPipeline& pipeline);
    const CaptureFormat& selected_format() const;
    std::string default_filename() const;
    void set_output_path(const std::filesystem::path& path);
    bool draw_ffmpeg_controls();
    void draw_capture_picker();
    void draw_export_settings();
    void draw_live_status();
    void choose_export_directory();
    std::filesystem::path export_destination() const;
    void start_export();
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
        VideoExtent display{};
        std::optional<unsigned> last_slot;
        unsigned capture_slot = 0;
        bool include_cursor = true;
        LiveState state = LiveState::Recording;
        std::unique_ptr<LiveVideo> encoder;
    };

    std::optional<LiveJob> m_live;
    RecordingSource m_source;
    std::optional<CameraSelection> m_camera_override;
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

    struct ImageJob
    {
        std::filesystem::path destination;
        VideoExtent source{};
        VideoExtent target{};
        VideoExtent display{};
        VideoPixelFormat pixels{};
    };

    struct SizeChoice
    {
        bool viewport = false;
        VideoExtent preset{};
    };

    SizeChoice& size_choice();
    const SizeChoice& size_choice() const;
    bool use_viewport() const;
    bool native_size() const;
    bool m_image_mode = false;
    std::array<SizeChoice, 3> m_image_sizes{};
    std::array<SizeChoice, 3> m_video_sizes{};
    EditorPipeline* m_frame_pipeline = nullptr;
    bool m_follows_viewport = false;
    bool m_preview_changed = false;
    std::optional<CameraSelection> m_preview_source;
    std::size_t m_image_format = 0;
    std::size_t m_video_format = 0;
    std::array<char, 1024> m_image_path{};
    std::optional<ImageJob> m_image;
    std::future<std::filesystem::path> m_image_save;
    std::string m_image_status;

    FfmpegTool m_ffmpeg;
    std::optional<ExportJob> m_export;
    const EditorPipeline* m_export_pipeline = nullptr;
    bool m_export_pose_ready = false;
    std::array<char, 1024> m_export_path{};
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
