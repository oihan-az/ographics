#include <omega_editor/assets/mesh_thumbnail_cache.hpp>

#include <omega_editor/rendering/preview_pipeline.hpp>
#include <omega_editor/ui/imgui_layer.hpp>

#include <omega/graphics/graphics_system.hpp>
#include <omega/material/materials/pbr_opaque_material.hpp>
#include <omega/mesh/gpu_mesh_system.hpp>
#include <omega/mesh/mesh_system.hpp>

#include <algorithm>
#include <cassert>
#include <utility>

namespace omega_editor
{

MeshThumbnailCache::MeshThumbnailCache(omega::GraphicsSystem& graphics, ImGuiLayer& imgui,
                                       PreviewMaterial preview_material)
    : m_graphics(graphics), m_imgui(imgui), m_preview_material(preview_material),
      m_cache(graphics.max_frames_in_flight(), max_thumbnails, max_unused_frames)
{
    m_pending.resize(graphics.max_frames_in_flight());
}

std::optional<ImTextureID> MeshThumbnailCache::get_thumbnail(Key mesh, bool priority)
{
    if (!is_valid(mesh))
        return std::nullopt;

    if (priority)
        m_priority = mesh;

    return m_cache.get_thumbnail(mesh, mesh_revision);
}

bool MeshThumbnailCache::is_valid(Key mesh) const
{
    const auto& meshes = m_graphics.meshes();

    const auto* data = meshes.get(mesh);

    if (!data || data->vertex_count == 0)
        return false;

    if (m_unsupported.contains(mesh))
        return false;

    // The preview PBR pipeline uses the standard vertex layout.
    // The built-in sphere provides our reference layout.
    const auto* sphere = meshes.get(m_graphics.sphere_mesh());

    if (!sphere)
        return false;

    return data->layout.value == sphere->layout.value;
}

bool MeshThumbnailCache::is_pending(Key mesh) const
{
    return std::any_of(m_pending.begin(), m_pending.end(),
                       [mesh](const auto& pending) { return pending && pending->mesh == mesh; });
}

std::optional<MeshThumbnailCache::Key> MeshThumbnailCache::select_request()
{
    const auto requests = m_cache.pending_requests();

    auto& gpu_meshes = m_graphics.gpu_meshes();

    bool residency_requested = false;

    const auto eligible = [&](Key mesh)
    {
        return is_valid(mesh) && !is_pending(mesh) &&
               std::find(requests.begin(), requests.end(), mesh) != requests.end();
    };

    const auto ready = [&](Key mesh)
    {
        if (!eligible(mesh))
            return false;

        // A residency change is already pending.
        if (gpu_meshes.is_pending(mesh))
            return false;

        if (!gpu_meshes.is_resident(mesh))
        {
            // Limit new residency requests to one per
            // preparation attempt.
            if (!residency_requested)
            {
                residency_requested = true;

                gpu_meshes.make_resident(mesh);
            }

            return false;
        }

        return gpu_meshes.get_draw_data(mesh).is_valid();
    };

    // Prioritize the mesh inspector.
    if (m_priority && ready(*m_priority))
        return m_priority;

    // Continue preparing the previous mesh.
    if (m_request && ready(*m_request))
        return m_request;

    // Select another requested thumbnail.
    for (const Key& mesh : requests)
    {
        if (ready(mesh))
            return mesh;
    }

    return std::nullopt;
}

bool MeshThumbnailCache::prepare_render(PreviewPipeline& pipeline)
{
    pipeline.set_copy_target(nullptr);

    if (!m_graphics.materials().get(m_preview_material))
    {
        m_request.reset();
        m_target.reset();

        return false;
    }

    const auto mesh = select_request();

    if (!mesh)
    {
        m_request.reset();
        m_target.reset();

        return false;
    }

    m_cache.get_thumbnail(*mesh, mesh_revision);

    m_request = mesh;

    // Configure the mesh and normalize its transformation.
    if (!pipeline.set_mesh_preview(*mesh))
    {
        // Do not repeatedly attempt to render an unsupported
        // or degenerate mesh.
        m_unsupported.insert(*mesh);

        m_request.reset();
        m_target.reset();

        return false;
    }

    // Create the output image only when needed.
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
        return false;

    // Bind the shared neutral material.
    pipeline.set_material(m_preview_material);

    pipeline.set_copy_target(m_target->image.get());

    return true;
}

void MeshThumbnailCache::finish_render(PreviewPipeline& pipeline, uint32_t frame_index)
{
    assert(frame_index < m_pending.size());

    const bool copied = pipeline.copy_recorded();

    pipeline.set_copy_target(nullptr);

    if (copied)
    {
        assert(m_request);
        assert(m_target);
        assert(!m_pending[frame_index]);

        // Keep the image alive until the preview fence signals.
        m_pending[frame_index].emplace(PendingThumbnail{*m_request, std::move(m_target)});

        m_request.reset();
    }

    // Release the pipeline binding, even if the copy failed.
    // Another cache may use the pipeline in the next frame.
    pipeline.set_material({});
}

void MeshThumbnailCache::complete_thumbnail(uint32_t frame_index)
{
    auto& pending = m_pending[frame_index];

    if (!pending)
        return;

    if (is_valid(pending->mesh))
    {
        m_cache.publish(pending->mesh, pending->image, false, mesh_revision);
    }

    pending.reset();
}

void MeshThumbnailCache::begin_frame(uint32_t frame_index)
{
    assert(frame_index < m_pending.size());

    m_priority.reset();

    // The engine has waited for this frame slot.
    m_cache.begin_frame(frame_index);

    // The editor has waited for the preview submission.
    complete_thumbnail(frame_index);

    // Remove unsupported handles whose CPU assets no longer exist.
    std::erase_if(m_unsupported, [this](Key mesh) { return m_graphics.meshes().get(mesh) == nullptr; });

    // Perform cache maintenance even if this cache is not
    // selected for rendering during the current frame.
    m_cache.collect_unused([this](Key mesh) { return is_valid(mesh); });
}

void MeshThumbnailCache::clear(PreviewPipeline& pipeline)
{
    // Called after waiting for all preview submissions.
    pipeline.set_copy_target(nullptr);
    pipeline.set_material({});

    m_target.reset();

    for (auto& pending : m_pending)
        pending.reset();

    m_request.reset();
    m_priority.reset();

    m_unsupported.clear();

    m_cache.clear();
}

} // namespace omega_editor