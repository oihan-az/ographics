#ifndef OMEGA_EDITOR_IMGUI_LAYER_HPP
#define OMEGA_EDITOR_IMGUI_LAYER_HPP

#include <imgui.h>

#include <memory>
#include <optional>

namespace ogfx
{

class CommandBuffer;
class ImageView;
struct RenderPassDesc;

} // namespace ogfx

namespace oplatform
{

class Window;

} // namespace oplatform

namespace omega
{

class GraphicsSystem;

} // namespace omega

namespace omega_editor
{

class ImGuiLayer
{
  public:
    ImGuiLayer();
    ~ImGuiLayer();

    ImGuiLayer(const ImGuiLayer&) = delete;
    ImGuiLayer& operator=(const ImGuiLayer&) = delete;

    void initialize(const oplatform::Window& window, omega::GraphicsSystem& graphics,
                    const ogfx::RenderPassDesc& render_pass_desc);
    void begin_frame();
    void end_frame();
    void render(ogfx::CommandBuffer& command_buffer);
    void shutdown();

    std::optional<ImTextureID> register_image(const ogfx::ImageView& view);
    void unregister_image(ImTextureID texture);

  private:
    bool m_initialized = false;

    omega::GraphicsSystem* m_graphics = nullptr;

    struct Impl;
    std::unique_ptr<Impl> m_impl;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_IMGUI_LAYER_HPP
