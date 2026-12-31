#include <omega_editor/rendering/editor_pipeline.hpp>
#include <omega_editor/rendering/selection_highlight_feature.hpp>
#include <omega_editor/rendering/ui_feature.hpp>

#include <omega_graphics/features/presentation/to_swapchain_feature.hpp>
#include <omega_graphics/graphics_system.hpp>
#include <omega_graphics/render_view_utils.hpp>

#include <ogfx/swapchain.hpp>

#include <imgui.h>

#include <stdexcept>
#include <utility>

namespace omega_editor
{

void EditorPipeline::setup(EditorPipelineDesc& desc)
{
    if (m_scene_pipeline || !desc.scene_pipeline)
        throw std::logic_error("EditorPipeline requires a new scene pipeline");

    m_camera = desc.scene.camera;
    m_camera_type = desc.scene.camera_type;
    m_scene_pipeline = std::move(desc.scene_pipeline);

    m_scene_pipeline->build(*this, desc.scene);
    const auto output = m_scene_pipeline->output();
    if (!output.color.image.is_valid() || !output.color.view.is_valid())
        throw std::logic_error("Scene pipeline did not produce a valid color output");

    // Read scene color before any editor feature can write overlays to it
    m_scene_color = output.color.image;
    auto* capture = render_graph().add_node<orendergraph::GeneralContext>(
        "Record Scene Color",
        [this](orendergraph::RenderGraph& graph, auto&) { graph.read(m_scene_color, ogfx::ImageState::TransferSrc); });
    capture->set_execute(
        [this](orendergraph::RenderGraph& graph, ogfx::CommandBuffer& command, auto&)
        {
            // Saves can coincide with a live editor recording or scene export
            if (m_thumbnail_buffer && !m_thumbnail_recorded)
            {
                command.copy_image_to_host_buffer({graph.get_resource(m_scene_color), m_thumbnail_buffer.get()});
                m_thumbnail_recorded = true;
            }

            if (m_capture_requested != RecordingSource::Scene)
                return;
            m_capture_requested.reset();
            command.copy_image_to_host_buffer({graph.get_resource(m_scene_color), m_recording_buffer.get()});
            m_capture_recorded = true;
        });

    for (const auto& module : desc.modules)
    {
        if (!module.register_debug_visualizations)
            continue;

        module.register_debug_visualizations(
            *this, m_debug_visualizations, m_scene_pipeline->debug_resources(), output, desc.scene,
            [this, &cameras = desc.scene.cameras]()
            { return omega::make_render_view(m_camera, m_camera_type, cameras); },
            [this, &transforms = desc.scene.transforms]()
            { return omega::make_render_view_pose(m_camera, transforms); });
        m_debug_visualizations.finish_plugin(module.runtime.id, module.display_name);
    }

    // Capture the active visualization before selection outlines, gizmos and editor UI
    auto* viewport_capture = render_graph().add_node<orendergraph::GeneralContext>(
        "Capture Viewport",
        [this](orendergraph::RenderGraph& graph, auto&) { graph.read(m_scene_color, ogfx::ImageState::TransferSrc); });
    viewport_capture->set_execution_condition([this] { return m_capture_requested == RecordingSource::Viewport; });
    viewport_capture->set_execute(
        [this](orendergraph::RenderGraph& graph, ogfx::CommandBuffer& command, auto&)
        {
            m_capture_requested.reset();
            command.copy_image_to_host_buffer({graph.get_resource(m_scene_color), m_recording_buffer.get()});
            m_capture_recorded = true;
        });

    // Scene pipelines without depth can still be displayed
    // Depth-dependent selection overlays are currently omitted for those pipelines
    if (output.depth)
    {
        if (!output.depth->image.is_valid() || !output.depth->view.is_valid())
            throw std::logic_error("Scene pipeline produced an invalid depth output");

        SelectionHighlightFeatureDesc highlight_desc{.color_image = output.color.image,
                                                     .color_image_view = output.color.view,
                                                     .depth_image = output.depth->image,
                                                     .depth_image_view = output.depth->view,
                                                     .graphics = desc.scene.graphics,
                                                     .draw_list = desc.highlight_draw_list,
                                                     .settings = desc.highlight_settings,
                                                     .view = [this, &cameras = desc.scene.cameras]()
                                                     {
                                                         return omega::make_render_view(m_camera, m_camera_type,
                                                                                        cameras);
                                                     }};

        m_selection_highlight_feature = &add_feature<SelectionHighlightFeature>(highlight_desc, "Selection Highlights");
    }

    omega::ToSwapchainDesc to_swapchain_desc{output.color.image, desc.scene.graphics};
    m_to_swapchain = &add_feature<omega::ToSwapchain>(to_swapchain_desc, "To Swapchain");

    UIFeatureDesc ui_feature_desc{m_to_swapchain->swapchain_images(), desc.imgui_layer, desc.platform,
                                  desc.scene.graphics};
    const bool can_record_editor = desc.scene.graphics.swapchain().supports_readback();
    // The graph transitions the composited image to Present after any readback
    ui_feature_desc.present_after_render = !can_record_editor;
    add_feature<UIFeature>(ui_feature_desc, "UI");

    // Read only the acquired image after the scene and ImGui have been composed
    if (can_record_editor)
    {
        auto& graphics = desc.scene.graphics;
        std::vector<orendergraph::ResourceAccess<ogfx::Image>*> reads;
        auto* editor_capture = render_graph().add_node<orendergraph::GeneralContext>(
            "Record Editor Color",
            [this, &reads](orendergraph::RenderGraph& graph, auto&)
            {
                for (const auto& image : m_to_swapchain->swapchain_images())
                    reads.push_back(&graph.read(image, ogfx::ImageState::TransferSrc));
            });
        editor_capture->set_prepare(
            [this, &graphics, reads = std::move(reads)](orendergraph::RenderGraph&)
            {
                for (std::size_t i = 0; i < reads.size(); ++i)
                    reads[i]->set_active(m_capture_requested == RecordingSource::Editor &&
                                         i == graphics.current_image_index());
            });
        editor_capture->set_execute(
            [this, &graphics](orendergraph::RenderGraph& graph, ogfx::CommandBuffer& command, auto&)
            {
                if (m_capture_requested != RecordingSource::Editor)
                    return;
                m_capture_requested.reset();
                const auto& image = m_to_swapchain->swapchain_images()[graphics.current_image_index()];
                command.copy_image_to_host_buffer({graph.get_resource(image), m_recording_buffer.get()});
                m_capture_recorded = true;
            });
    }
}

void EditorPipeline::prepare(omega::AssetUsageContext& usage)
{
    m_scene_pipeline->prepare(usage);
    if (m_selection_highlight_feature)
        m_selection_highlight_feature->prepare(usage);
}

void EditorPipeline::update(const omega::SceneFrameContext& frame)
{
    m_camera = frame.camera;
    m_camera_type = frame.camera_type;
    m_scene_pipeline->update(frame);
}

const ogfx::Image& EditorPipeline::recording_image(omega::GraphicsSystem& graphics, RecordingSource source)
{
    if (source == RecordingSource::Editor && !graphics.swapchain().supports_readback())
        throw std::runtime_error("This display surface does not support editor recording");

    const auto handle = source == RecordingSource::Editor
                            ? m_to_swapchain->swapchain_images()[graphics.current_image_index()]
                            : m_scene_color;
    const auto* image = render_graph().get_resource(handle);
    if (!image || !image->width() || !image->height())
        throw std::runtime_error("The active pipeline has no recording output");
    return *image;
}

VideoExtent EditorPipeline::recording_extent(omega::GraphicsSystem& graphics, RecordingSource source)
{
    const auto& image = recording_image(graphics, source);
    return {image.width(), image.height()};
}

VideoPixelFormat EditorPipeline::recording_format(omega::GraphicsSystem& graphics, RecordingSource source)
{
    switch (recording_image(graphics, source).format())
    {
    case ogfx::Format::RGBA8_UNORM:
    case ogfx::Format::RGBA8_SRGB:
        return VideoPixelFormat::Rgba;
    case ogfx::Format::BGRA8_UNORM:
    case ogfx::Format::BGRA8_SRGB:
        return VideoPixelFormat::Bgra;
    default:
        throw std::runtime_error("The pipeline output format is unsupported for recording");
    }
}

namespace
{

std::unique_ptr<ogfx::Buffer> make_readback_buffer(omega::GraphicsSystem& graphics, uint64_t bytes)
{
    auto buffer = std::make_unique<ogfx::Buffer>(
        graphics.physical_device(), graphics.device(),
        ogfx::BufferDesc{bytes, ogfx::BufferUsage::TransferDst,
                         ogfx::MemoryProperty::HostVisible | ogfx::MemoryProperty::HostCoherent});
    buffer->allocate_memory();
    buffer->bind_memory();
    return buffer;
}

} // namespace

void EditorPipeline::request_thumbnail(omega::GraphicsSystem& graphics)
{
    const auto [width, height] = recording_extent(graphics, RecordingSource::Scene);
    m_thumbnail_buffer = make_readback_buffer(graphics, uint64_t(width) * height * 4);
    m_thumbnail_recorded = false;
}

std::unique_ptr<ogfx::Buffer> EditorPipeline::take_thumbnail(omega::GraphicsSystem& graphics)
{
    if (!m_thumbnail_recorded)
    {
        m_thumbnail_buffer.reset();
        throw std::runtime_error("No scene color was captured");
    }
    graphics.wait_rendered_frame();
    m_thumbnail_recorded = false;
    return std::move(m_thumbnail_buffer);
}

void EditorPipeline::request_recording_frame(omega::GraphicsSystem& graphics, RecordingSource source)
{
    const auto [width, height] = recording_extent(graphics, source);
    const auto bytes = static_cast<uint64_t>(width) * height * 4;
    if (!m_recording_buffer || m_recording_buffer->size() != bytes)
        m_recording_buffer = make_readback_buffer(graphics, bytes);

    m_capture_recorded = false;
    m_capture_requested = source;
}

std::span<const unsigned char> EditorPipeline::recording_frame()
{
    if (!std::exchange(m_capture_recorded, false))
        throw std::runtime_error("The scene pipeline did not produce an export frame");

    auto* data = static_cast<const unsigned char*>(m_recording_buffer->map_coherent());
    if (!data)
        throw std::runtime_error("Could not map the scene readback buffer");
    return {data, static_cast<std::size_t>(m_recording_buffer->size())};
}

void EditorPipeline::release_recording_buffer()
{
    m_capture_requested.reset();
    m_capture_recorded = false;
    m_recording_buffer.reset();
}

void EditorPipeline::set_viewport(const omega::RenderRegion& region)
{
    m_to_swapchain->set_destination_region(region);
    const ImVec4 color = ImGui::GetStyleColorVec4(ImGuiCol_MenuBarBg);
    m_to_swapchain->set_clear_color({color.x, color.y, color.z, color.w});
    if (m_selection_highlight_feature)
        m_selection_highlight_feature->set_viewport_size(region.width, region.height);
}

} // namespace omega_editor
