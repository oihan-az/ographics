#include <omega_editor/rendering/editor_pipeline.hpp>
#include <omega_editor/rendering/selection_highlight_feature.hpp>
#include <omega_editor/rendering/ui_feature.hpp>

#include <omega_graphics/features/presentation/to_swapchain_feature.hpp>
#include <omega_graphics/graphics_system.hpp>
#include <omega_graphics/render_view_utils.hpp>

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
    }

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
    add_feature<UIFeature>(ui_feature_desc, "UI");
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

void EditorPipeline::set_viewport(const omega::RenderRegion& region)
{
    m_to_swapchain->set_destination_region(region);
    const ImVec4 color = ImGui::GetStyleColorVec4(ImGuiCol_MenuBarBg);
    m_to_swapchain->set_clear_color({color.x, color.y, color.z, color.w});
    if (m_selection_highlight_feature)
        m_selection_highlight_feature->set_viewport_size(region.width, region.height);
}

} // namespace omega_editor
