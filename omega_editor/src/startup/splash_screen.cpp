#include <omega_editor/startup/splash_screen.hpp>

#include <omega_editor/ui/fonts.hpp>
#include <omega_editor/ui/imgui_layer.hpp>

#include <omega/assets/texture_loader.hpp>
#include <omega/core/loading/loading_snapshot.hpp>
#include <omega/graphics/graphics_system.hpp>

#include <ogfx/command_buffer.hpp>
#include <ogfx/image.hpp>
#include <ogfx/image_view.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <stdexcept>
#include <utility>

namespace omega_editor
{

SplashScreen::SplashScreen(omega::GraphicsSystem& graphics, ImGuiLayer& imgui) : m_graphics(graphics), m_imgui(imgui) {}

SplashScreen::~SplashScreen()
{
    shutdown();
}

bool SplashScreen::initialize(const std::filesystem::path& image_path)
{
    shutdown();

    // Load the CPU-side image.

    omega::TextureAsset texture;

    if (!omega::TextureLoader::load(image_path, texture))
        return false;

    // Splash artwork is expected to be an ordinary
    // 8-bit RGB or RGBA image.

    if (texture.format != ogfx::Format::RGBA8_UNORM || texture.width == 0 || texture.height == 0 ||
        texture.subresources.empty())
    {
        return false;
    }

    const auto& pixels = texture.subresources.front().data;

    if (pixels.empty())
        return false;

    // Create the GPU image.

    ogfx::ImageDesc image_desc{};

    image_desc.type = ogfx::ImageType::Image2D;

    image_desc.width = texture.width;
    image_desc.height = texture.height;
    image_desc.depth = 1;

    image_desc.mip_levels = 1;
    image_desc.array_layers = 1;

    image_desc.format = ogfx::Format::RGBA8_UNORM;

    image_desc.usage = ogfx::ImageUsage::TransferDst | ogfx::ImageUsage::Sampled;

    auto image = std::make_shared<ogfx::Image>(m_graphics.physical_device(), m_graphics.device(), image_desc);

    image->allocate_memory();
    image->bind_memory();

    // Upload the image.

    auto& uploads = m_graphics.assets().uploads();

    auto* batch = uploads.begin();

    if (!batch)
    {
        throw std::runtime_error("Failed to begin splash image upload");
    }

    omega::GpuSubmissionTracker::Token submission;

    try
    {
        // Keep the destination image alive until the
        // upload submission has completed.

        batch->usage.protect(image);

        const auto source = batch->stage(pixels, 4);

        // Undefined -> TransferDst

        ogfx::ImageTransitionInfo transition{};

        transition.image = image.get();

        transition.aspect = ogfx::ImageAspect::Color;

        transition.old_state = ogfx::ImageState::Undefined;

        transition.new_state = ogfx::ImageState::TransferDst;

        transition.mip_level_count = 1;
        transition.array_layer_count = 1;

        batch->commands.transition_image(transition);

        // Copy staging data into the image.

        ogfx::BufferToImageCopyInfo copy{};

        copy.buffer = source.buffer;
        copy.buffer_offset = source.offset;

        copy.image = image.get();
        copy.aspect = ogfx::ImageAspect::Color;

        copy.width = texture.width;
        copy.height = texture.height;
        copy.depth = 1;

        copy.array_layer_count = 1;

        batch->commands.copy_buffer_to_image(copy);

        // TransferDst -> ShaderRead

        transition.old_state = ogfx::ImageState::TransferDst;

        transition.new_state = ogfx::ImageState::ShaderRead;

        batch->commands.transition_image(transition);

        submission = uploads.submit();
    }
    catch (...)
    {
        uploads.cancel();

        throw;
    }

    // The branding image must be available before
    // displaying the first splash frame.

    m_graphics.submissions().wait(submission);

    // Create the image view.

    ogfx::ImageViewDesc view_desc{};

    view_desc.image = image.get();

    view_desc.type = ogfx::ImageViewType::View2D;
    view_desc.aspect = ogfx::ImageAspect::Color;

    view_desc.base_mip_level = 0;
    view_desc.mip_level_count = 1;

    view_desc.base_array_layer = 0;
    view_desc.array_layer_count = 1;

    auto image_view = std::make_unique<ogfx::ImageView>(view_desc);

    // Register the image with ImGui.

    auto texture_id = m_imgui.register_image(*image_view);

    if (!texture_id)
    {
        throw std::runtime_error("Failed to register splash image");
    }

    // Transfer ownership only after initialization
    // has completed successfully.

    m_image = std::move(image);
    m_image_view = std::move(image_view);
    m_texture_id = texture_id;

    m_image_aspect = static_cast<float>(texture.width) / static_cast<float>(texture.height);

    return true;
}

void SplashScreen::shutdown()
{
    if (!m_image)
        return;

    // The image and its descriptor may still be
    // referenced by an in-flight splash frame.

    m_graphics.device().wait_idle();

    if (m_texture_id)
    {
        m_imgui.unregister_image(*m_texture_id);

        m_texture_id.reset();
    }

    m_image_view.reset();
    m_image.reset();

    m_image_aspect = 1.0f;
}

void SplashScreen::render(const omega::LoadingSnapshot& loading)
{
    const ImGuiViewport* viewport = ImGui::GetMainViewport();

    if (viewport->Size.x <= 0.0f || viewport->Size.y <= 0.0f)
    {
        return;
    }

    ImDrawList& draw = *ImGui::GetBackgroundDrawList();

    const ImVec2 min = viewport->Pos;

    const ImVec2 max{min.x + viewport->Size.x, min.y + viewport->Size.y};

    // Background

    draw.AddRectFilled(min, max, ImGui::GetColorU32(ImGuiCol_WindowBg));

    // Reserve a small bottom area for loading information.

    const float loading_height = std::min(68.0f, viewport->Size.y);

    const float loading_y = max.y - loading_height;

    const ImVec2 branding_max{max.x, loading_y};

    const ImVec2 loading_min{min.x, loading_y};

    render_branding(draw, min, branding_max);

    render_loading(draw, loading_min, max, loading);
}

void SplashScreen::render_branding(ImDrawList& draw, const ImVec2& min, const ImVec2& max)
{
    const float width = max.x - min.x;
    const float height = max.y - min.y;

    if (width <= 0.0f || height <= 0.0f)
        return;

    if (m_texture_id)
    {
        // Fit the image inside the branding region
        // without changing its aspect ratio.

        const float region_aspect = width / height;

        float image_width = width;
        float image_height = height;

        if (m_image_aspect > region_aspect)
        {
            image_height = image_width / m_image_aspect;
        }
        else
        {
            image_width = image_height * m_image_aspect;
        }

        // Center the image.

        const ImVec2 image_min{min.x + (width - image_width) * 0.5f, min.y + (height - image_height) * 0.5f};

        const ImVec2 image_max{image_min.x + image_width, image_min.y + image_height};

        draw.AddImage(*m_texture_id, image_min, image_max);

        return;
    }

    // Fallback branding when the image is unavailable.

    const Fonts::ScopedFont font(Fonts::semibold(), 32.0f);

    constexpr const char* title = "OMEGA ENGINE";

    const ImVec2 text_size = ImGui::CalcTextSize(title);

    const ImVec2 text_position{min.x + (width - text_size.x) * 0.5f, min.y + (height - text_size.y) * 0.5f};

    draw.PushClipRect(min, max, true);

    draw.AddText(text_position, ImGui::GetColorU32(ImGuiCol_Text), title);

    draw.PopClipRect();
}

void SplashScreen::render_loading(ImDrawList& draw, const ImVec2& min, const ImVec2& max,
                                  const omega::LoadingSnapshot& loading)
{
    constexpr float horizontal_padding = 20.0f;
    constexpr float bottom_padding = 18.0f;

    constexpr float bar_height = 3.0f;
    constexpr float text_spacing = 10.0f;

    const float width = max.x - min.x;

    if (width <= horizontal_padding * 2.0f)
        return;

    // Loading region background.

    draw.AddRectFilled(min, max, ImGui::GetColorU32(ImGuiCol_WindowBg));

    draw.PushClipRect(min, max, true);

    // Progress bar geometry.

    const ImVec2 bar_min{min.x + horizontal_padding, max.y - bottom_padding - bar_height};

    const ImVec2 bar_max{max.x - horizontal_padding, bar_min.y + bar_height};

    const float bar_width = bar_max.x - bar_min.x;

    const float progress = std::clamp(loading.total_progress, 0.0f, 1.0f);

    const float progress_x = bar_min.x + bar_width * progress;

    // Colors

    const ImU32 track_color = ImGui::GetColorU32(ImGuiCol_FrameBg);

    const ImU32 accent_color = ImGui::GetColorU32(ImGuiCol_SliderGrab);

    const ImU32 text_color = ImGui::GetColorU32(ImGuiCol_Text);

    const ImU32 secondary_color = ImGui::GetColorU32(ImGuiCol_TextDisabled);

    // Progress track.

    draw.AddRectFilled(bar_min, bar_max, track_color);

    // Completed progress.

    if (progress > 0.0f)
    {
        draw.AddRectFilled(bar_min, ImVec2(progress_x, bar_max.y), accent_color);
    }

    // Indeterminate animation.
    //
    // The animated segment remains entirely inside
    // the unfinished portion of the progress bar.

    if (loading.state == omega::LoadingState::Running && loading.indeterminate && progress < 1.0f)
    {
        const float remaining_width = bar_max.x - progress_x;

        const float segment_width = std::min(48.0f, remaining_width * 0.3f);

        const float animation_range = remaining_width - segment_width;

        if (animation_range > 0.0f)
        {
            const float phase = static_cast<float>(std::fmod(ImGui::GetTime(), 1.6) / 1.6);

            // Ping-pong movement.

            const float t = 1.0f - std::abs(phase * 2.0f - 1.0f);

            const float segment_x = progress_x + animation_range * t;

            draw.AddRectFilled(ImVec2(segment_x, bar_min.y), ImVec2(segment_x + segment_width, bar_max.y),
                               ImGui::GetColorU32(ImGuiCol_SliderGrabActive, 0.65f));
        }
    }

    // Loading status.

    const char* status = loading.status.empty() ? "Starting..." : loading.status.c_str();

    // Display the actual reported progress,
    // not the indeterminate animation.

    char percentage[16];

    std::snprintf(percentage, sizeof(percentage), "%d%%", static_cast<int>(progress * 100.0f));

    const Fonts::ScopedFont font(Fonts::regular());

    const ImVec2 percentage_size = ImGui::CalcTextSize(percentage);

    const float text_y = bar_min.y - text_spacing - ImGui::GetTextLineHeight();

    const ImVec2 percentage_position{bar_max.x - percentage_size.x, text_y};

    // Percentage

    draw.AddText(percentage_position, secondary_color, percentage);

    // Status text is clipped before the percentage
    // so that long loading messages cannot overlap it.

    const float status_max_x = percentage_position.x - 12.0f;

    if (status_max_x > bar_min.x)
    {
        draw.PushClipRect(ImVec2(bar_min.x, min.y), ImVec2(status_max_x, bar_min.y), true);

        draw.AddText(ImVec2(bar_min.x, text_y), text_color, status);

        draw.PopClipRect();
    }

    draw.PopClipRect();
}

} // namespace omega_editor