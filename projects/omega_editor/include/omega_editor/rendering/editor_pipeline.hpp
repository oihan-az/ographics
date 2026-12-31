#ifndef OMEGA_EDITOR_EDITOR_PIPELINE_HPP
#define OMEGA_EDITOR_EDITOR_PIPELINE_HPP

#include <omega_graphics/assets/rendering/asset_prepared_pipeline.hpp>
#include <omega_graphics/pipelines/scene_pipeline.hpp>

#include <omega_editor/rendering/debug_visualization_registry.hpp>
#include <omega_editor/editor_module.hpp>
#include <omega_editor/recording/video_encoder.hpp>

#include <ogfx/buffer.hpp>

#include <memory>

namespace omega
{
class PlatformSystem;
class ToSwapchain;
struct RenderRegion;
} // namespace omega

namespace omega_editor
{

class ImGuiLayer;
struct SelectionHighlightSettings;
class HighlightDrawList;
class SelectionHighlightFeature;

struct EditorPipelineDesc
{
    omega::ScenePipelineDesc scene;
    std::unique_ptr<omega::IScenePipeline> scene_pipeline;

    ImGuiLayer& imgui_layer;
    omega::PlatformSystem& platform;

    const HighlightDrawList& highlight_draw_list;
    const SelectionHighlightSettings& highlight_settings;
    std::span<const EditorModule> modules;
};

enum class RecordingSource
{
    Scene,
    Viewport,
    Editor
};

class EditorPipeline : public omega::AssetPreparedPipeline
{
  public:
    using omega::AssetPreparedPipeline::AssetPreparedPipeline;

    void setup(EditorPipelineDesc& desc);
    void prepare(omega::AssetUsageContext& usage) override;
    void update(const omega::SceneFrameContext& frame);
    void set_viewport(const omega::RenderRegion& region);
    VideoExtent recording_extent(omega::GraphicsSystem& graphics, RecordingSource source);
    VideoPixelFormat recording_format(omega::GraphicsSystem& graphics, RecordingSource source);
    void request_recording_frame(omega::GraphicsSystem& graphics, RecordingSource source);
    std::span<const unsigned char> recording_frame();
    void release_recording_buffer();

    void request_thumbnail(omega::GraphicsSystem& graphics);
    std::unique_ptr<ogfx::Buffer> take_thumbnail(omega::GraphicsSystem& graphics);
    nlohmann::json scene_configuration() const { return m_scene_pipeline->configuration(); }
    DebugVisualizationRegistry& debug_visualizations() { return m_debug_visualizations; }

  private:
    const ogfx::Image& recording_image(omega::GraphicsSystem& graphics, RecordingSource source);

    std::unique_ptr<omega::IScenePipeline> m_scene_pipeline;
    DebugVisualizationRegistry m_debug_visualizations;

    omega::Entity m_camera{};
    omega::CameraType m_camera_type{};

    orendergraph::ResourceHandle<ogfx::Image> m_scene_color;
    std::unique_ptr<ogfx::Buffer> m_recording_buffer;
    std::optional<RecordingSource> m_capture_requested;
    bool m_capture_recorded = false;

    std::unique_ptr<ogfx::Buffer> m_thumbnail_buffer;
    bool m_thumbnail_recorded = false;

    omega::ToSwapchain* m_to_swapchain = nullptr;
    SelectionHighlightFeature* m_selection_highlight_feature = nullptr;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_EDITOR_PIPELINE_HPP
