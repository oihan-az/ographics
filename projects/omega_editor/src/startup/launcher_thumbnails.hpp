#ifndef OMEGA_EDITOR_LAUNCHER_THUMBNAILS_HPP
#define OMEGA_EDITOR_LAUNCHER_THUMBNAILS_HPP

#include "project_thumbnail.hpp"

#include <omega_editor/assets/thumbnail_image.hpp>
#include <omega_graphics/graphics_system.hpp>
#include <ogfx/buffer.hpp>
#include <ogfx/command_buffer.hpp>

#include <optional>
#include <unordered_map>

namespace omega_editor
{

// Owned by the launcher session. Row callbacks only request visible previews
// Retain descriptors across search, pinning and removal until the last draw retires
class LauncherThumbnails
{
  public:
    LauncherThumbnails(omega::GraphicsSystem& graphics, ImGuiLayer& imgui) : m_graphics(graphics), m_imgui(imgui) {}

    ~LauncherThumbnails()
    {
        if (!m_entries.empty())
            m_graphics.device().wait_idle();
    }

    void begin_frame()
    {
        m_graphics.submissions().poll();
        m_remaining = 2;
    }

    std::optional<ImTextureID> get(const std::filesystem::path& manifest)
    {
        if (const auto it = m_entries.find(manifest); it != m_entries.end())
        {
            const auto& entry = it->second;
            if (entry.image && entry.submission.complete())
                return entry.image->texture_id;
            return std::nullopt;
        }
        if (!m_remaining)
            return std::nullopt;

        --m_remaining;
        auto& entry = m_entries[manifest];
        try
        {
            const auto pixels = project_thumbnail::load(manifest);
            if (!pixels.empty() && !upload(entry, pixels))
                m_entries.erase(manifest); // Staging is busy. Retry on a later frame
        }
        catch (const std::exception&)
        {
            // Cache a failed preview as missing. Opening the project is independent
            entry.image.reset();
        }
        return std::nullopt;
    }

  private:
    struct Entry
    {
        std::unique_ptr<ThumbnailImage> image;
        omega::GpuSubmissionTracker::Token submission;
    };

    bool upload(Entry& entry, const std::vector<unsigned char>& pixels)
    {
        auto& uploads = m_graphics.assets().uploads();
        auto* batch = uploads.begin();
        if (!batch)
            return false;

        try
        {
            entry.image = create_thumbnail_image(
                m_graphics, m_imgui, {project_thumbnail::width, project_thumbnail::height, ogfx::Format::RGBA8_UNORM});
            if (!entry.image)
            {
                uploads.cancel();
                return true;
            }
            auto source = batch->stage(std::as_bytes(std::span(pixels)), 4);
            ogfx::ImageTransitionInfo transition{};
            transition.image = entry.image->image.get();
            transition.aspect = ogfx::ImageAspect::Color;
            transition.old_state = ogfx::ImageState::Undefined;
            transition.new_state = ogfx::ImageState::TransferDst;
            transition.mip_level_count = 1;
            transition.array_layer_count = 1;
            batch->commands.transition_image(transition);

            ogfx::BufferToImageCopyInfo copy{};
            copy.buffer = source.buffer;
            copy.buffer_offset = source.offset;
            copy.image = entry.image->image.get();
            copy.aspect = ogfx::ImageAspect::Color;
            copy.width = project_thumbnail::width;
            copy.height = project_thumbnail::height;
            copy.depth = 1;
            copy.array_layer_count = 1;
            batch->commands.copy_buffer_to_image(copy);

            transition.old_state = ogfx::ImageState::TransferDst;
            transition.new_state = ogfx::ImageState::ShaderRead;
            batch->commands.transition_image(transition);

            entry.submission = uploads.submit();
            return true;
        }
        catch (...)
        {
            uploads.cancel();
            throw;
        }
    }

    omega::GraphicsSystem& m_graphics;
    ImGuiLayer& m_imgui;
    std::unordered_map<std::filesystem::path, Entry> m_entries;
    unsigned m_remaining = 0;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_LAUNCHER_THUMBNAILS_HPP
