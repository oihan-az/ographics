#include <omega_editor/rendering/splash_pipeline.hpp>
#include <omega_editor/rendering/ui_feature.hpp>

namespace omega_editor
{

void SplashPipeline::setup(const SplashPipelineDesc& desc)
{
    UIFeatureDesc ui_desc{.m_swapchain_images = {},

                          .imgui_layer = desc.imgui_layer,

                          .platform = desc.platform,
                          .graphics = desc.graphics,

                          .load_op = ogfx::LoadOp::Clear,

                          .clear_color = desc.clear_color};

    add_feature<UIFeature>(ui_desc, "Splash UI");
}

} // namespace omega_editor
