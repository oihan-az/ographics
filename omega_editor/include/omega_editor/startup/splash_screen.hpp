#ifndef OMEGA_EDITOR_SPLASH_SCREEN_HPP
#define OMEGA_EDITOR_SPLASH_SCREEN_HPP

#include <imgui.h>

#include <filesystem>
#include <memory>
#include <optional>

namespace ogfx
{

class Image;
class ImageView;

} // namespace ogfx

namespace omega
{

class GraphicsSystem;
struct LoadingSnapshot;

} // namespace omega

namespace omega_editor
{

class ImGuiLayer;

class SplashScreen
{
  public:
    SplashScreen(omega::GraphicsSystem& graphics, ImGuiLayer& imgui);

    ~SplashScreen();

    SplashScreen(const SplashScreen&) = delete;
    SplashScreen& operator=(const SplashScreen&) = delete;

    bool initialize(const std::filesystem::path& image_path);

    void render(const omega::LoadingSnapshot& loading);

    void shutdown();

  private:
    omega::GraphicsSystem& m_graphics;
    ImGuiLayer& m_imgui;

    // Branding image resources

    std::shared_ptr<ogfx::Image> m_image;
    std::unique_ptr<ogfx::ImageView> m_image_view;

    std::optional<ImTextureID> m_texture_id;

    float m_image_aspect = 1.0f;

    // Rendering

    void render_branding(ImDrawList& draw, const ImVec2& min, const ImVec2& max);

    void render_loading(ImDrawList& draw, const ImVec2& min, const ImVec2& max, const omega::LoadingSnapshot& loading);
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_SPLASH_SCREEN_HPP