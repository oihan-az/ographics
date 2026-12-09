#ifndef OMEGA_EDITOR_IMGUI_LAYER_HPP
#define OMEGA_EDITOR_IMGUI_LAYER_HPP

#include <imgui.h>

#include <optional>
#include <memory>

namespace ogfx
{
class CommandBuffer;
class ImageView;
} // namespace ogfx

namespace omega
{
class PlatformSystem;
class GraphicsSystem;
} // namespace omega

namespace omega_editor
{

class UIFeature;
class TextureThumbnailCache;

class ImGuiLayer
{
  public:
    ImGuiLayer();
    ~ImGuiLayer();

    ImGuiLayer(const ImGuiLayer&) = delete;
    ImGuiLayer& operator=(const ImGuiLayer&) = delete;

    void initialize(omega::PlatformSystem& platform, omega::GraphicsSystem& graphics, UIFeature& ui_render_feature);
    void begin_frame();
    void end_frame();
    void render(ogfx::CommandBuffer& command_buffer);
    void shutdown();

    std::optional<ImTextureID> register_image(const ogfx::ImageView& view);
    void unregister_image(ImTextureID texture);

    TextureThumbnailCache& thumbnails();

    void prepare_render(ogfx::CommandBuffer& command_buffer);

  private:
    bool m_initialized = false;

    omega::GraphicsSystem* m_graphics = nullptr;
    std::unique_ptr<TextureThumbnailCache> m_thumbnails;

    struct Impl;
    std::unique_ptr<Impl> m_impl;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_IMGUI_LAYER_HPP