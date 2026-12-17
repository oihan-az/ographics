#ifndef OMEGA_EDITOR_UI_ONLY_PIPELINE_HPP
#define OMEGA_EDITOR_UI_ONLY_PIPELINE_HPP

#include <orenderer/render_pipeline.hpp>

#include <ogfx/commands/render_pass_commands.hpp>

namespace omega
{

class PlatformSystem;
class GraphicsSystem;

} // namespace omega

namespace omega_editor
{

class ImGuiLayer;

struct UIOnlyPipelineDesc
{
    ImGuiLayer& imgui_layer;

    omega::PlatformSystem& platform;
    omega::GraphicsSystem& graphics;

    ogfx::ClearColor clear_color{0.06f, 0.07f, 0.08f, 1.0f};
};

class UIOnlyPipeline : public orenderer::RenderPipeline
{
  public:
    using orenderer::RenderPipeline::RenderPipeline;

    void setup(const UIOnlyPipelineDesc& desc);
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_UI_ONLY_PIPELINE_HPP
