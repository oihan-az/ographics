#include <omega_editor/assets/material_thumbnail_cache.hpp>

#include <omega_editor/rendering/preview_pipeline.hpp>
#include <omega_editor/ui/imgui_layer.hpp>

#include <omega/graphics/graphics_system.hpp>

#include <algorithm>
#include <cassert>
#include <utility>

namespace omega_editor
{

MaterialThumbnailCache::MaterialThumbnailCache(omega::GraphicsSystem& graphics, ImGuiLayer& imgui)
    : m_graphics(graphics), m_imgui(imgui), m_cache(graphics.max_frames_in_flight(), max_thumbnails, max_unused_frames)
{
    m_pending.resize(graphics.max_frames_in_flight());
}

std::optional<ImTextureID> MaterialThumbnailCache::get_thumbnail(const Key& material, bool priority)
{
    if (!is_valid(material))
        return std::nullopt;

    if (priority)
        m_priority = material;

    return m_cache.get_thumbnail(material, m_graphics.materials().revision());
}

bool MaterialThumbnailCache::is_valid(const Key& material) const
{
    const auto it = m_handlers.find(material.type);
    if (it == m_handlers.end())
        return false;

    return it->second.has(material, m_graphics.materials());
}

bool MaterialThumbnailCache::is_pending(const Key& material) const
{
    return std::any_of(m_pending.begin(), m_pending.end(),
                       [&material](const auto& pending) { return pending && pending->request.material == material; });
}

std::optional<MaterialThumbnailCache::Key> MaterialThumbnailCache::select_request() const
{
    const auto requests = m_cache.pending_requests();

    const auto eligible = [&](const Key& material)
    {
        return is_valid(material) && !is_pending(material) &&
               std::find(requests.begin(), requests.end(), material) != requests.end();
    };

    // Prioritize the material inspector
    if (m_priority && eligible(*m_priority))
        return m_priority;

    // Continue preparing the previous material
    if (m_request && eligible(m_request->material))
        return m_request->material;

    // Select another requested thumbnail
    for (const Key& material : requests)
    {
        if (is_valid(material) && !is_pending(material))
            return material;
    }

    return std::nullopt;
}

void MaterialThumbnailCache::prepare_render(PreviewPipeline& pipeline)
{
    pipeline.set_copy_target(nullptr);

    const auto& materials = m_graphics.materials();

    m_cache.collect_unused([this](const Key& material) { return is_valid(material); });

    const auto material = select_request();

    if (!material)
    {
        set_preview_material(pipeline, std::nullopt);

        m_request.reset();
        m_target.reset();

        return;
    }

    const uint64_t revision = materials.revision();

    m_cache.get_thumbnail(*material, revision);

    m_request = Request{*material, revision};

    if (!m_target)
    {
        const omega::RenderExtent extent = pipeline.extent();

        ThumbnailImageDesc desc{};
        desc.width = extent.width;
        desc.height = extent.height;
        desc.format = ogfx::Format::RGBA16_FLOAT;

        m_target = create_thumbnail_image(m_graphics, m_imgui, desc);
    }

    if (!m_target)
    {
        set_preview_material(pipeline, std::nullopt);

        return;
    }

    set_preview_material(pipeline, material);

    pipeline.set_copy_target(m_target->image.get());
}

void MaterialThumbnailCache::finish_render(PreviewPipeline& pipeline, uint32_t frame_index)
{
    assert(frame_index < m_pending.size());

    const bool copied = pipeline.copy_recorded();

    pipeline.set_copy_target(nullptr);

    if (!copied)
        return;

    assert(m_request);
    assert(m_target);
    assert(!m_pending[frame_index]);

    // The preview submission now owns the image until its fence signals
    m_pending[frame_index].emplace(PendingThumbnail{*m_request, std::move(m_target)});

    m_request.reset();

    set_preview_material(pipeline, std::nullopt);
}

void MaterialThumbnailCache::set_preview_material(PreviewPipeline& pipeline, const std::optional<Key>& material)
{
    if (m_active_material == material)
        return;

    // Clear the previous material when switching preview types
    // or when there is no material to render
    if (m_active_material && (!material || m_active_material->type != material->type))
    {
        const auto& handler = m_handlers.at(m_active_material->type);

        handler.select(pipeline, nullptr);
    }

    m_active_material = material;

    if (m_active_material)
    {
        const auto& handler = m_handlers.at(m_active_material->type);

        handler.select(pipeline, &*m_active_material);
    }
}

void MaterialThumbnailCache::complete_thumbnail(uint32_t frame_index)
{
    auto& pending = m_pending[frame_index];
    if (!pending)
        return;

    const bool valid = is_valid(pending->request.material) && m_graphics.materials().revision() == pending->request.revision;
    if (valid)
    {
        m_cache.publish(pending->request.material, pending->image, false, pending->request.revision);
    }

    pending.reset();
}

void MaterialThumbnailCache::begin_frame(uint32_t frame_index)
{
    assert(frame_index < m_pending.size());

    m_priority.reset();

    // The engine has already waited for this frame slot
    m_cache.begin_frame(frame_index);

    // The editor has also waited for the corresponding preview fence
    complete_thumbnail(frame_index);
}

void MaterialThumbnailCache::clear(PreviewPipeline& pipeline)
{
    pipeline.set_copy_target(nullptr);

    set_preview_material(pipeline, std::nullopt);

    m_target.reset();

    for (auto& pending : m_pending)
        pending.reset();

    m_request.reset();
    m_priority.reset();

    m_cache.clear();
}

} // namespace omega_editor