#include <omega_shadows/features/shadows/shadow_map_gen.hpp>

#include <orenderer/render_feature_context.hpp>
#include <orendergraph/node_context/raster_context.hpp>
#include <orendergraph/render_graph.hpp>

#include <ogfx/command_buffer.hpp>
#include <ogfx/commands/barrier_commands.hpp>
#include <ogfx/commands/binding_commands.hpp>
#include <ogfx/commands/render_pass_commands.hpp>
#include <ogfx/device.hpp>
#include <ogfx/image.hpp>
#include <ogfx/image_view.hpp>

#include <omega_graphics/camera/camera_system.hpp>
#include <omega_ecs/component/component_system.hpp>
#include <omega/core/math/matrix4.hpp>
#include <omega/core/math/matrix_projection.hpp>
#include <omega_graphics/graphics_system.hpp>
#include <omega_graphics/loader/loader.hpp>
#include <omega_graphics/mesh/vertex.hpp>
#include <omega_opaque_material/renderable/opaque_renderable.hpp>
#include <omega_scene/transform/transform_system.hpp>
#include <omega_opaque_material/material/materials/opaque_material.hpp>
#include <omega_opaque_material/material/materials/opaque_material_gpu_traits.hpp>
#include <omega_graphics/assets/assets/material/material_bindings.hpp>

#include <algorithm>
#include <bit>
#include <cmath>
#include <filesystem>
#include <limits>
#include <stdexcept>
#include <unordered_set>
#include <utility>

namespace omega
{
namespace
{

struct ShadowDrawConstants
{
    Matrix4 model;
    Matrix4 light_view_projection;
};

struct ShadowAlphaConstants
{
    float alpha_factor = 1.0f;
    float alpha_cutoff = 0.5f;
    uint32_t flags = 0;
    uint32_t padding = 0;
};

static_assert(sizeof(ShadowDrawConstants) == 128);
static_assert(sizeof(ShadowAlphaConstants) == 16);

constexpr uint32_t alpha_mask_enabled = 1u << 0;
constexpr uint32_t has_base_color = 1u << 1;

uint32_t tile_resolution(uint32_t requested, const ShadowAtlasSettings& settings)
{
    const uint32_t bounded = std::clamp(requested, settings.min_tile_resolution, settings.max_tile_resolution);
    return std::max(settings.min_tile_resolution, std::bit_floor(bounded));
}

void transition_depth_image(ogfx::CommandBuffer& cmd, ogfx::Image* image, ogfx::ImageState before,
                            ogfx::ImageState after)
{
    if (before == after)
        return;

    ogfx::ImageTransitionInfo info{};
    info.image = image;
    info.old_state = before;
    info.new_state = after;
    info.aspect = ogfx::ImageAspect::Depth;
    info.base_mip_level = 0;
    info.mip_level_count = 1;
    info.base_array_layer = 0;
    info.array_layer_count = 1;
    cmd.transition_image(info);
}

} // namespace

ShadowMapGen::ShadowMapGen(const ShadowMapGenDesc& desc)
    : m_desc(desc),
      m_atlases(desc.atlas_settings),
      m_directional_shadow_events(desc.graphics.max_frames_in_flight()),
      m_spot_shadow_events(desc.graphics.max_frames_in_flight()),
      m_point_shadow_events(desc.graphics.max_frames_in_flight()),
      m_directional_light_events(desc.graphics.max_frames_in_flight()),
      m_spot_light_events(desc.graphics.max_frames_in_flight()),
      m_point_light_events(desc.graphics.max_frames_in_flight()),
      m_perspective_camera_events(desc.graphics.max_frames_in_flight()),
      m_orthogonal_camera_events(desc.graphics.max_frames_in_flight())
{
}

void ShadowMapGen::build(orenderer::RenderFeatureContext& ctx)
{
    orendergraph::RenderGraph& rg = ctx.render_graph();
    const auto& limits = rg.device().resource_limits();
    const auto total = std::min(limits.max_per_stage_sampled_images, limits.max_resource_set_sampled_images);
    m_page_limit = total > m_desc.reserved_sampled_images ? total - m_desc.reserved_sampled_images : 0u;
    if (atlas_settings().max_atlases > m_page_limit)
        throw std::runtime_error("Shadow atlas capacity exceeds the pipeline sampled-image limit");
    m_material_sampler = rg.get_resource(rg.create_resource<ogfx::Sampler>(ogfx::SamplerDesc{}));
    m_bindings = std::make_unique<MaterialBindingCache>(rg.device(), m_desc.graphics.resource_allocator());

    add_node(rg);

    m_atlas_fallback = create_atlas_page_resource(rg, 1);
}

const ShadowMapGen::ShadowRegistry& ShadowMapGen::registry(ShadowMapType type) const
{
    switch (type)
    {
    case ShadowMapType::Directional:
        return m_directional_views;
    case ShadowMapType::Spot:
        return m_spot_views;
    case ShadowMapType::Point:
        return m_point_views;
    }
    throw std::runtime_error("ShadowMapGen: Invalid shadow map type");
}

uint32_t ShadowMapGen::view_count(ShadowMapType type, Entity light) const
{
    const auto& views = registry(type);
    const auto it = views.find(light);
    return it == views.end() ? 0u : static_cast<uint32_t>(it->second.size());
}

std::optional<ShadowMapGen::ShadowViewInfo> ShadowMapGen::shadow_view(ShadowMapType type, Entity light,
                                                                      uint32_t index) const
{
    const auto& views = registry(type);
    const auto it = views.find(light);
    if (it == views.end() || index >= it->second.size())
        return std::nullopt;

    const ShadowView& view = it->second[index];
    return ShadowViewInfo{view.placement, view.view_projection, view.resolution};
}

uint32_t ShadowMapGen::cascade_count(Entity light) const
{
    return view_count(ShadowMapType::Directional, light);
}

const ShadowMapGen::DirectionalCascadeInfo* ShadowMapGen::cascade_info(Entity light, uint32_t index) const
{
    const auto it = m_directional_views.find(light);
    if (it == m_directional_views.end() || index >= it->second.size())
        return nullptr;

    const auto& info = it->second[index].cascade_info;
    return info ? &*info : nullptr;
}

std::optional<ShadowMapGen::AtlasPageInfo> ShadowMapGen::atlas_page(ShadowAtlasPageHandle page) const
{
    const auto it = m_atlas_pages.find(page.index);
    if (it == m_atlas_pages.end() || it->second.handle != page)
        return std::nullopt;

    const AtlasPageResource& resource = it->second;
    return AtlasPageInfo{resource.handle, resource.image, resource.sampled_view, resource.resolution};
}

std::vector<ShadowMapGen::AtlasPageInfo> ShadowMapGen::atlas_pages() const
{
    std::vector<AtlasPageInfo> result;
    result.reserve(m_atlas_pages.size());
    for (const auto& [index, page] : m_atlas_pages)
    {
        result.push_back(AtlasPageInfo{page.handle, page.image, page.sampled_view, page.resolution});
    }
    std::sort(result.begin(), result.end(),
              [](const AtlasPageInfo& a, const AtlasPageInfo& b) { return a.handle.index < b.handle.index; });
    return result;
}

bool ShadowMapGen::set_atlas_configuration(const ShadowAtlasSettings& atlas, uint32_t budget)
{
    if (!atlas.valid() || atlas.max_atlases > m_page_limit || !budget || budget > atlas.max_atlases)
        return false;

    const bool rebuild = atlas != atlas_settings();
    // Never resize the active allocator or its descriptor set in place
    if (!rebuild && budget != page_budget() && !set_page_budget(budget))
        return false;
    m_desc.atlas_settings = atlas;
    m_pending_budget = budget;
    m_rebuild_requested = rebuild;
    return true;
}

bool ShadowMapGen::take_pipeline_rebuild_request()
{
    return std::exchange(m_rebuild_requested, false);
}

bool ShadowMapGen::set_page_budget(uint32_t budget)
{
    const uint32_t previous = m_atlases.page_budget();
    if (!m_atlases.set_page_budget(budget))
        return false;

    if (m_atlases.page_budget() > previous)
        m_retry_pending = true;

    return true;
}

orendergraph::ResourceHandle<ogfx::Image> ShadowMapGen::image(ShadowMapType type, Entity light, uint32_t index) const
{
    const auto view = shadow_view(type, light, index);
    if (!view)
        return {};

    const auto page = atlas_page(view->placement.handle.page);
    return page ? page->image : orendergraph::ResourceHandle<ogfx::Image>{};
}

orendergraph::ResourceHandle<ogfx::ImageView> ShadowMapGen::sampled_view(ShadowMapType type, Entity light,
                                                                         uint32_t index) const
{
    const auto view = shadow_view(type, light, index);
    if (!view)
        return {};

    const auto page = atlas_page(view->placement.handle.page);
    return page ? page->sampled_view : orendergraph::ResourceHandle<ogfx::ImageView>{};
}

orendergraph::ResourceHandle<ogfx::ImageView> ShadowMapGen::fallback_view(ShadowMapType) const
{
    return m_atlas_fallback.sampled_view;
}

const ShadowLodState* ShadowMapGen::lod_state(ShadowMapType type, Entity light) const
{
    const ShadowLodRegistry* registry = nullptr;
    switch (type)
    {
    case ShadowMapType::Spot:
        registry = &m_spot_lod;
        break;

    case ShadowMapType::Point:
        registry = &m_point_lod;
        break;

    default:
        return nullptr;
    }

    const auto it = registry->find(light);
    return it != registry->end() ? &it->second : nullptr;
}

bool ShadowMapGen::is_pending(ShadowMapType type, Entity light) const
{
    switch (type)
    {
    case ShadowMapType::Directional:
        return m_pending_directional.contains(light);

    case ShadowMapType::Spot:
        return m_pending_spot.contains(light);

    case ShadowMapType::Point:
        return m_pending_point.contains(light);
    }

    return false;
}

ShadowMapGen::AtlasPageResource ShadowMapGen::create_atlas_page_resource(orendergraph::RenderGraph& rg,
                                                                         uint32_t resolution)
{
    AtlasPageResource page{};
    page.resolution = resolution;

    ogfx::ImageDesc image_desc{};
    image_desc.width = resolution;
    image_desc.height = resolution;
    image_desc.format = ogfx::Format::D32_FLOAT;
    image_desc.usage = ogfx::ImageUsage::DepthStencil | ogfx::ImageUsage::Sampled;
    image_desc.mip_levels = 1;
    image_desc.array_layers = 1;
    image_desc.type = ogfx::ImageType::Image2D;
    page.image = rg.create_resource<ogfx::Image>(image_desc);

    ogfx::ImageViewDesc view_desc{};
    view_desc.image = rg.get_resource(page.image);
    view_desc.type = ogfx::ImageViewType::View2D;
    view_desc.aspect = ogfx::ImageAspect::Depth;
    view_desc.base_array_layer = 0;
    view_desc.array_layer_count = 1;
    view_desc.base_mip_level = 0;
    view_desc.mip_level_count = 1;
    page.sampled_view = rg.create_resource<ogfx::ImageView>(view_desc);

    ogfx::FramebufferDesc framebuffer_desc{};
    framebuffer_desc.attachments = {rg.get_resource(page.sampled_view)};
    framebuffer_desc.width = resolution;
    framebuffer_desc.height = resolution;
    page.framebuffer_index =
        m_shadow_node->context().add_framebuffer(rg, m_shadow_node->descriptor(), framebuffer_desc);

    return page;
}

void ShadowMapGen::destroy_atlas_page_resource(orendergraph::RenderGraph& rg, AtlasPageResource& page)
{
    m_shadow_node->context().remove_framebuffer(rg, m_shadow_node->descriptor(), page.framebuffer_index);

    rg.release_resource(page.sampled_view);
    rg.release_resource(page.image);
}

void ShadowMapGen::ensure_atlas_page_resource(orendergraph::RenderGraph& rg, ShadowAtlasPageHandle page)
{
    const auto it = m_atlas_pages.find(page.index);
    if (it != m_atlas_pages.end())
    {
        if (it->second.handle != page)
            throw std::logic_error("ShadowMapGen: Atlas page generation mismatch");

        return;
    }

    AtlasPageResource resource = create_atlas_page_resource(rg, m_atlases.settings().resolution);
    resource.handle = page;
    m_atlas_pages.emplace(page.index, std::move(resource));
    m_change_journal.record_page_created(page);
}

void ShadowMapGen::retire_atlas_region(ShadowAtlasRegionHandle handle)
{
    m_retired_atlas_regions.push_back({handle, m_desc.graphics.max_frames_in_flight() + 1u});
}

bool ShadowMapGen::collect_retired_atlas_regions()
{
    bool freed_any = false;
    for (auto it = m_retired_atlas_regions.begin(); it != m_retired_atlas_regions.end();)
    {
        if (it->frames_remaining > 0)
            --it->frames_remaining;

        if (it->frames_remaining == 0)
        {
            if (!m_atlases.release(it->handle))
                throw std::logic_error("ShadowMapGen: Invalid retired atlas allocation");

            freed_any = true;
            it = m_retired_atlas_regions.erase(it);
        }
        else
        {
            ++it;
        }
    }

    // Keep empty atlas pages alive
    return freed_any;
}

void ShadowMapGen::retire_atlas_page(AtlasPageResource handle)
{
    m_retired_atlas_pages.push_back({handle, m_desc.graphics.max_frames_in_flight() + 1u});
}

void ShadowMapGen::retire_empty_atlas_pages()
{
    for (const ShadowAtlasPageStats& stats : m_atlases.pages())
    {
        if (stats.allocation_count != 0)
            continue;

        const ShadowAtlasPageHandle handle = stats.page;

        const auto it = m_atlas_pages.find(handle.index);
        if (it == m_atlas_pages.end() || it->second.handle != handle)
            throw std::logic_error("ShadowMapGen: Missing empty atlas page resource");

        // Keep the resources alive until previous frames do no longer use them
        retire_atlas_page(std::move(it->second));
        if (!m_atlases.destroy_empty_page(handle))
            throw std::logic_error("ShadowMapGen: Failed to destroy empty atlas page");

        m_change_journal.record_page_removed(handle);

        // Immediately remove from the active page registry
        m_atlas_pages.erase(it);
    }
}

void ShadowMapGen::collect_retired_atlas_pages(orendergraph::RenderGraph& rg)
{
    for (auto it = m_retired_atlas_pages.begin(); it != m_retired_atlas_pages.end();)
    {
        if (it->frames_remaining > 0)
            --it->frames_remaining;

        if (it->frames_remaining == 0)
        {
            destroy_atlas_page_resource(rg, it->resource);
            it = m_retired_atlas_pages.erase(it);
        }
        else
        {
            ++it;
        }
    }
}

void ShadowMapGen::compact_atlas()
{
    struct Candidate
    {
        ShadowMapType type;
        Entity light;
        uint32_t view_index;
        uint32_t page_index;
        uint32_t resolution;
    };

    std::vector<Candidate> candidates;
    const auto collect = [&](ShadowMapType type, const ShadowRegistry& registry)
    {
        for (const auto& [light, views] : registry)
        {
            for (uint32_t i = 0; i < views.size(); ++i)
            {
                const ShadowView& view = views[i];

                candidates.push_back({type, light, i, view.placement.handle.page.index, view.resolution});
            }
        }
    };

    collect(ShadowMapType::Directional, m_directional_views);
    collect(ShadowMapType::Spot, m_spot_views);
    collect(ShadowMapType::Point, m_point_views);

    // Pack lower-index pages first, prioritizing larger allocations
    std::sort(candidates.begin(), candidates.end(),
              [](const Candidate& a, const Candidate& b)
              {
                  if (a.page_index != b.page_index)
                      return a.page_index < b.page_index;

                  return a.resolution > b.resolution;
              });

    const auto registry_for = [this](ShadowMapType type) -> ShadowRegistry&
    {
        switch (type)
        {
        case ShadowMapType::Directional:
            return m_directional_views;
        case ShadowMapType::Spot:
            return m_spot_views;
        case ShadowMapType::Point:
            return m_point_views;
        }

        throw std::logic_error("Invalid shadow type");
    };

    for (const Candidate& candidate : candidates)
    {
        ShadowRegistry& views = registry_for(candidate.type);
        ShadowView& view = views.at(candidate.light)[candidate.view_index];
        const ShadowAtlasPageHandle old_page = view.placement.handle.page;
        const auto placement = m_atlases.relocate_to_lower_page(view.placement.handle);
        if (!placement)
            continue;

        // Update the actual placement used by the shadow renderer
        view.placement = *placement;

        // Update the GPU shadow view metadata
        m_change_journal.record_light_updated(candidate.type, candidate.light);
    }
}

bool ShadowMapGen::update_views(orendergraph::RenderGraph& rg, ShadowRegistry& registry, Entity light,
                                const std::vector<RequestedView>& requests, bool preserve_existing)
{
    const auto old_it = registry.find(light);
    const std::vector<ShadowView>* old_views = old_it == registry.end() ? nullptr : &old_it->second;

    std::vector<ShadowView> replacement;
    replacement.reserve(requests.size());
    std::vector<ShadowAtlasRegionHandle> newly_allocated;
    newly_allocated.reserve(requests.size());

    for (size_t i = 0; i < requests.size(); ++i)
    {
        const RequestedView& request = requests[i];
        ShadowView view{};
        view.view_projection = request.view_projection;
        view.resolution = request.resolution;
        view.cascade_info = request.cascade_info;

        if (old_views && i < old_views->size() && (*old_views)[i].resolution == request.resolution)
        {
            view.placement = (*old_views)[i].placement;
        }
        else
        {
            const auto placement = m_atlases.allocate(request.resolution);
            if (!placement)
            {
                // Create the atlas pages to match the allocator
                for (const ShadowView& view : replacement)
                    ensure_atlas_page_resource(rg, view.placement.handle.page);

                // Release only unpublished allocations
                for (ShadowAtlasRegionHandle handle : newly_allocated)
                    m_atlases.release(handle);

                // Local-light view remains unchanged
                if (preserve_existing && old_views && old_views->size() == requests.size())
                {
                    auto& existing = old_it->second;
                    for (size_t j = 0; j < existing.size(); ++j)
                    {
                        // Keep the existing resolution and placement,
                        // but update the light's projection matrices
                        existing[j].view_projection = requests[j].view_projection;
                    }

                    return false;
                }

                remove_views(registry, light);
                return false;
            }

            view.placement = *placement;
            newly_allocated.push_back(placement->handle);
        }

        replacement.push_back(std::move(view));
    }

    // Create resources only once the complete view group has been reserved
    // On failure, release unpublished allocations and leave the old group intact
    try
    {
        for (const ShadowView& view : replacement)
            ensure_atlas_page_resource(rg, view.placement.handle.page);
    }
    catch (...)
    {
        for (ShadowAtlasRegionHandle handle : newly_allocated)
            m_atlases.release(handle);

        throw;
    }

    if (old_views)
    {
        for (size_t i = 0; i < old_views->size(); ++i)
        {
            const bool reused = i < replacement.size() &&
                                (*old_views)[i].placement.handle.page == replacement[i].placement.handle.page &&
                                (*old_views)[i].placement.handle.tile == replacement[i].placement.handle.tile;

            if (!reused)
                retire_atlas_region((*old_views)[i].placement.handle);
        }
    }

    registry[light] = std::move(replacement);
    return true;
}

void ShadowMapGen::remove_views(ShadowRegistry& registry, Entity light)
{
    const auto it = registry.find(light);
    if (it == registry.end())
        return;

    for (const ShadowView& view : it->second)
        retire_atlas_region(view.placement.handle);

    registry.erase(it);
}

bool ShadowMapGen::synchronize_directional(orendergraph::RenderGraph& rg, Entity light)
{
    const DirectionalShadow* shadow = m_desc.components.get<DirectionalShadow>(light);
    if (!shadow || !m_desc.components.get<DirectionalLight>(light))
    {
        remove_views(m_directional_views, light);
        m_pending_directional.erase(light);
        return true;
    }

    const PerspectiveCamera* perspective = m_desc.camera_type == CameraType::Perspective
                                               ? m_desc.components.get<PerspectiveCamera>(m_desc.camera)
                                               : nullptr;

    const OrthogonalCamera* orthogonal = m_desc.camera_type == CameraType::Orthographic
                                             ? m_desc.components.get<OrthogonalCamera>(m_desc.camera)
                                             : nullptr;
    if (!perspective && !orthogonal)
    {
        remove_views(m_directional_views, light);
        return false;
    }

    const float camera_near = perspective ? perspective->proj.near_plane : orthogonal->proj.near_plane;
    const float camera_far = perspective ? perspective->proj.far_plane : orthogonal->proj.far_plane;
    const CameraData camera_data = m_desc.cameras.get_camera_data(m_desc.camera, m_desc.camera_type);
    const Matrix4& camera_world = m_desc.transforms.get_world_matrix(m_desc.camera);

    const Matrix4& light_world = m_desc.transforms.get_world_matrix(light);
    Vector3 light_scale, light_position, light_skew;
    Vector4 light_perspective;
    Quaternion light_rotation;
    decompose(light_world, light_scale, light_rotation, light_position, light_skew, light_perspective);

    ShadowCascadeSettings settings = shadow->cascades;
    const uint32_t base_resolution = tile_resolution(shadow->map.resolution, m_atlases.settings());
    const std::vector<ShadowCascade> cascades =
        calculate_shadow_cascades(settings, base_resolution, camera_near, camera_far);

    std::vector<RequestedView> requests;
    requests.reserve(cascades.size());
    for (ShadowCascade cascade : cascades)
    {
        // The split function can produce non-power-of-two resolutions
        // Quantize BEFORE calculating texel snapping/projection
        cascade.resolution = tile_resolution(cascade.resolution, m_atlases.settings());
        const ShadowCascadeProjection projection = calculate_shadow_cascade_projection(
            cascade, camera_world, camera_data.projection, light_rotation, settings.max_occluder_distance);

        RequestedView request{};
        request.resolution = cascade.resolution;
        request.view_projection = projection.view_projection;
        request.cascade_info = DirectionalCascadeInfo{cascade, projection};
        requests.push_back(std::move(request));
    }

    return update_views(rg, m_directional_views, light, requests, true);
}

bool ShadowMapGen::synchronize_spot(orendergraph::RenderGraph& rg, Entity light)
{
    const SpotShadow* shadow = m_desc.components.get<SpotShadow>(light);
    const SpotLight* spot = m_desc.components.get<SpotLight>(light);
    if (!shadow || !spot)
    {
        remove_views(m_spot_views, light);
        m_spot_lod.erase(light);
        m_pending_spot.erase(light);
        return true;
    }

    const uint32_t resolution = local_shadow_resolution(m_spot_lod, light, shadow->map.resolution);

    // Shadow culled
    if (resolution == 0)
    {
        remove_views(m_spot_views, light);
        return true;
    }

    const float near_plane = std::max(shadow->near_plane, 0.001f);
    const float far_plane = std::max(spot->range, near_plane + 0.01f);

    PerspectiveProjection projection{};
    projection.field_of_view = spot->outer_angle;
    projection.aspect_ratio = 1.0f;
    projection.near_plane = near_plane;
    projection.far_plane = far_plane;

    const Matrix4& world = m_desc.transforms.get_world_matrix(light);
    const Matrix4 view = inverse(world);

    RequestedView request{};
    request.resolution = resolution;
    request.view_projection = perspective_projection(projection) * view;

    return update_views(rg, m_spot_views, light, {request}, true);
}

bool ShadowMapGen::synchronize_point(orendergraph::RenderGraph& rg, Entity light)
{
    const PointShadow* shadow = m_desc.components.get<PointShadow>(light);
    const PointLight* point = m_desc.components.get<PointLight>(light);
    if (!shadow || !point)
    {
        remove_views(m_point_views, light);
        m_point_lod.erase(light);
        m_pending_point.erase(light);
        return true;
    }

    const uint32_t resolution = local_shadow_resolution(m_point_lod, light, shadow->map.resolution);

    // Shadow culled by
    if (resolution == 0)
    {
        remove_views(m_point_views, light);
        return true;
    }

    const float near_plane = std::max(shadow->near_plane, 0.001f);
    const float far_plane = std::max(point->range, near_plane + 0.01f);

    PerspectiveProjection projection{};
    projection.field_of_view = radians(90.0f);
    projection.aspect_ratio = 1.0f;
    projection.near_plane = near_plane;
    projection.far_plane = far_plane;

    const Matrix4 projection_matrix = perspective_projection(projection);

    const Matrix4& world = m_desc.transforms.get_world_matrix(light);
    const Vector3 position = Vector3(world[3]);

    // Cubemap face order: +X, -X, +Y, -Y, +Z, -Z
    constexpr std::array<Vector3, 6> directions = {{{1.0f, 0.0f, 0.0f},
                                                    {-1.0f, 0.0f, 0.0f},
                                                    {0.0f, 1.0f, 0.0f},
                                                    {0.0f, -1.0f, 0.0f},
                                                    {0.0f, 0.0f, 1.0f},
                                                    {0.0f, 0.0f, -1.0f}}};

    constexpr std::array<Vector3, 6> up_vectors = {{{0.0f, -1.0f, 0.0f},
                                                    {0.0f, -1.0f, 0.0f},
                                                    {0.0f, 0.0f, 1.0f},
                                                    {0.0f, 0.0f, -1.0f},
                                                    {0.0f, -1.0f, 0.0f},
                                                    {0.0f, -1.0f, 0.0f}}};

    std::vector<RequestedView> requests;
    requests.reserve(6);
    for (uint32_t face = 0; face < 6; ++face)
    {
        const Matrix4 view = glm::lookAtRH(position, position + directions[face], up_vectors[face]);

        RequestedView request{};
        request.resolution = resolution;
        request.view_projection = projection_matrix * view;

        requests.push_back(std::move(request));
    }

    return update_views(rg, m_point_views, light, requests, true);
}

void ShadowMapGen::process_events(orendergraph::RenderGraph& rg, bool retry_pending)
{
    const uint32_t frame = m_desc.graphics.current_frame();

    m_directional_shadow_events.capture(m_desc.events);
    m_spot_shadow_events.capture(m_desc.events);
    m_point_shadow_events.capture(m_desc.events);
    m_directional_light_events.capture(m_desc.events);
    m_spot_light_events.capture(m_desc.events);
    m_point_light_events.capture(m_desc.events);
    m_perspective_camera_events.capture(m_desc.events);
    m_orthogonal_camera_events.capture(m_desc.events);

    DirtyLights directional_dirty, spot_dirty, point_dirty;
    bool camera_dirty = m_camera_dirty || m_initial_sync;

    const auto mark_entities = [](const auto& events, DirtyLights& dirty)
    {
        for (const auto& event : events)
            dirty.insert(event.entity);
    };

    mark_entities(m_directional_shadow_events.get_events(frame), directional_dirty);
    mark_entities(m_spot_shadow_events.get_events(frame), spot_dirty);
    mark_entities(m_point_shadow_events.get_events(frame), point_dirty);
    mark_entities(m_directional_light_events.get_events(frame), directional_dirty);
    mark_entities(m_spot_light_events.get_events(frame), spot_dirty);
    mark_entities(m_point_light_events.get_events(frame), point_dirty);

    for (const auto& event : m_perspective_camera_events.get_events(frame))
    {
        if (event.entity == m_desc.camera)
            camera_dirty = true;
    }

    for (const auto& event : m_orthogonal_camera_events.get_events(frame))
    {
        if (event.entity == m_desc.camera)
            camera_dirty = true;
    }

    if (camera_dirty)
    {
        for (Entity light : m_desc.components.entities_with<DirectionalShadow>())
            directional_dirty.insert(light);

        for (const auto& [light, views] : m_directional_views)
            directional_dirty.insert(light);
    }

    if (m_initial_sync)
    {
        for (Entity light : m_desc.components.entities_with<SpotShadow>())
            spot_dirty.insert(light);
        for (Entity light : m_desc.components.entities_with<PointShadow>())
            point_dirty.insert(light);
    }

    if (retry_pending)
    {
        directional_dirty.insert(m_pending_directional.begin(), m_pending_directional.end());
        spot_dirty.insert(m_pending_spot.begin(), m_pending_spot.end());
        point_dirty.insert(m_pending_point.begin(), m_pending_point.end());
    }

    // Evaluate camera-dependent local shadow resolutions
    evaluate_local_shadow_lod(spot_dirty, point_dirty);

    const auto synchronize_dirty = [this, &rg](ShadowMapType type, const DirtyLights& dirty, ShadowRegistry& views,
                                               DirtyLights& pending,
                                               bool (ShadowMapGen::*synchronize)(orendergraph::RenderGraph&, Entity))
    {
        for (Entity light : dirty)
        {
            const bool had_views = views.contains(light);
            const bool success = (this->*synchronize)(rg, light);

            if (success)
                pending.erase(light);
            else
                pending.insert(light);

            const bool has_views = views.contains(light);
            if (has_views)
                m_change_journal.record_light_updated(type, light);
            else if (had_views)
                m_change_journal.record_light_removed(type, light);
        }
    };

    synchronize_dirty(ShadowMapType::Directional, directional_dirty, m_directional_views, m_pending_directional,
                      &ShadowMapGen::synchronize_directional);
    synchronize_dirty(ShadowMapType::Spot, spot_dirty, m_spot_views, m_pending_spot, &ShadowMapGen::synchronize_spot);
    synchronize_dirty(ShadowMapType::Point, point_dirty, m_point_views, m_pending_point,
                      &ShadowMapGen::synchronize_point);

    m_directional_shadow_events.clear(frame);
    m_spot_shadow_events.clear(frame);
    m_point_shadow_events.clear(frame);
    m_directional_light_events.clear(frame);
    m_spot_light_events.clear(frame);
    m_point_light_events.clear(frame);
    m_perspective_camera_events.clear(frame);
    m_orthogonal_camera_events.clear(frame);

    m_initial_sync = false;
    m_camera_dirty = false;
}

void ShadowMapGen::initialize_atlas_fallback(orendergraph::RenderGraph& rg, ogfx::CommandBuffer& cmd)
{
    if (m_atlas_fallback.initialized)
        return;

    const auto& ctx = m_shadow_node->context();
    const auto& desc = m_shadow_node->descriptor();
    if (m_atlas_fallback.framebuffer_index >= ctx.framebuffers.size())
        throw std::runtime_error("ShadowMapGen: Invalid fallback framebuffer index");

    ogfx::Framebuffer* framebuffer = ctx.framebuffers[m_atlas_fallback.framebuffer_index];
    if (!framebuffer)
        throw std::runtime_error("ShadowMapGen: Missing fallback framebuffer");

    transition_depth_image(cmd, rg.get_resource(m_atlas_fallback.image), ogfx::ImageState::Undefined,
                           ogfx::ImageState::DepthStencil);

    ogfx::RenderPassBeginInfo begin{};
    begin.render_pass = ctx.render_pass;
    begin.framebuffer = framebuffer;
    begin.offset_x = 0;
    begin.offset_y = 0;
    begin.width = 1;
    begin.height = 1;
    begin.clear_values = desc.clear_values;
    cmd.begin_render_pass(begin);
    cmd.end_render_pass();

    transition_depth_image(cmd, rg.get_resource(m_atlas_fallback.image), ogfx::ImageState::DepthStencil,
                           ogfx::ImageState::ShaderRead);

    m_atlas_fallback.initialized = true;
}

void ShadowMapGen::transition_all(orendergraph::RenderGraph& rg, ogfx::CommandBuffer& cmd, bool to_depth_attachment)
{
    for (auto& [index, page] : m_atlas_pages)
    {
        const auto before = to_depth_attachment
                                ? (page.initialized ? ogfx::ImageState::ShaderRead : ogfx::ImageState::Undefined)
                                : ogfx::ImageState::DepthStencil;
        const auto after = to_depth_attachment ? ogfx::ImageState::DepthStencil : ogfx::ImageState::ShaderRead;

        transition_depth_image(cmd, rg.get_resource(page.image), before, after);

        if (!to_depth_attachment)
            page.initialized = true;
    }
}

void ShadowMapGen::draw_shadow_casters(ogfx::CommandBuffer& cmd, const Matrix4& view_projection)
{
    auto& ctx = m_shadow_node->context();

    const ogfx::ResourceSet* bound_material = nullptr;

    for (const ShadowCasterDraw& caster : m_shadow_casters)
    {
        const GpuMeshDrawData& draw_data = caster.mesh;

        for (const GpuMeshVertexBinding& binding : draw_data.vertex_bindings)
        {
            ogfx::VertexBufferBindInfo bind{};
            bind.buffer = binding.buffer;
            bind.binding = binding.binding;
            bind.offset = binding.offset;

            cmd.bind_vertex_buffer(bind);
        }

        if (draw_data.is_indexed())
        {
            ogfx::IndexBufferBindInfo bind{};
            bind.buffer = draw_data.index_buffer;
            bind.offset = draw_data.index_offset;
            bind.index_type = draw_data.index_type;

            cmd.bind_index_buffer(bind);
        }

        // Bind the opaque material resource set when necessary
        if (bound_material != caster.material_set)
        {
            ogfx::ResourceSetBindInfo bind{};
            bind.layout = ctx.pipeline_layout;
            bind.pipeline_type = ogfx::PipelineType::Graphics;
            bind.set_index = 0;
            bind.resource_set = const_cast<ogfx::ResourceSet*>(caster.material_set);

            cmd.bind_resource_set(bind);

            bound_material = caster.material_set;
        }

        // Vertex constants
        ShadowDrawConstants constants{};
        constants.model = caster.model;
        constants.light_view_projection = view_projection;

        ogfx::InlineConstantsInfo push{};
        push.layout = ctx.pipeline_layout;
        push.stages = ogfx::ShaderStageFlags::Vertex;
        push.offset = 0;
        push.size = sizeof(constants);
        push.data = &constants;

        cmd.set_inline_constants(push);

        // Fragment constants
        ShadowAlphaConstants alpha{};
        alpha.alpha_factor = caster.alpha_factor;
        alpha.alpha_cutoff = caster.alpha_cutoff;
        alpha.flags = caster.flags;

        push.stages = ogfx::ShaderStageFlags::Fragment;
        push.offset = sizeof(ShadowDrawConstants);
        push.size = sizeof(alpha);
        push.data = &alpha;

        cmd.set_inline_constants(push);

        if (draw_data.is_indexed())
        {
            ogfx::DrawIndexedInfo draw{};
            draw.index_count = draw_data.index_count;
            draw.first_index = 0;

            cmd.draw_indexed(draw);
        }
        else
        {
            ogfx::DrawInfo draw{};
            draw.vertex_count = draw_data.vertex_count;
            draw.first_vertex = 0;

            cmd.draw(draw);
        }
    }
}

void ShadowMapGen::render_shadow_view(ogfx::CommandBuffer& cmd, const ShadowView& view)
{
    const auto page_it = m_atlas_pages.find(view.placement.handle.page.index);
    if (page_it == m_atlas_pages.end() || page_it->second.handle != view.placement.handle.page)
        throw std::runtime_error("ShadowMapGen: Missing shadow atlas page");

    const AtlasPageResource& page = page_it->second;
    const ShadowAtlasTile& tile = view.placement.tile;
    const auto& ctx = m_shadow_node->context();
    const auto& desc = m_shadow_node->descriptor();

    if (page.framebuffer_index >= ctx.framebuffers.size())
        throw std::runtime_error("ShadowMapGen: Invalid atlas framebuffer index");
    ogfx::Framebuffer* framebuffer = ctx.framebuffers[page.framebuffer_index];
    if (!framebuffer)
        throw std::runtime_error("ShadowMapGen: Missing atlas framebuffer");

    ogfx::RenderPassBeginInfo begin{};
    begin.render_pass = ctx.render_pass;
    begin.framebuffer = framebuffer;
    begin.offset_x = tile.x;
    begin.offset_y = tile.y;
    begin.width = tile.size;
    begin.height = tile.size;
    begin.clear_values = desc.clear_values;
    cmd.begin_render_pass(begin);

    ogfx::PipelineBindInfo pipeline{};
    pipeline.pipeline = ctx.pipeline;
    cmd.bind_pipeline(pipeline);

    ogfx::Viewport viewport{};
    viewport.x = static_cast<float>(tile.x);
    viewport.y = static_cast<float>(tile.y);
    viewport.width = static_cast<float>(tile.size);
    viewport.height = static_cast<float>(tile.size);
    viewport.min_depth = 0.0f;
    viewport.max_depth = 1.0f;
    cmd.set_viewport(viewport);

    ogfx::Scissor scissor{};
    scissor.x = tile.x;
    scissor.y = tile.y;
    scissor.width = tile.size;
    scissor.height = tile.size;
    cmd.set_scissor(scissor);

    draw_shadow_casters(cmd, view.view_projection);
    cmd.end_render_pass();
}

void ShadowMapGen::execute_registry(ogfx::CommandBuffer& cmd, const ShadowRegistry& registry)
{
    for (const auto& [light, views] : registry)
        for (const ShadowView& view : views)
            render_shadow_view(cmd, view);
}

void ShadowMapGen::execute_shadow_passes(ogfx::CommandBuffer& cmd)
{
    execute_registry(cmd, m_directional_views);
    execute_registry(cmd, m_spot_views);
    execute_registry(cmd, m_point_views);
}

void ShadowMapGen::add_node(orendergraph::RenderGraph& rg)
{
    m_shadow_node = rg.add_node<orendergraph::RasterContext>(
        "Shadow Map Generation",
        [this](orendergraph::RenderGraph&, orendergraph::RasterContext::Desc& desc)
        {
            ogfx::RenderPassAttachmentDesc depth{};
            depth.format = ogfx::Format::D32_FLOAT;
            depth.load_op = ogfx::LoadOp::Clear;
            depth.store_op = ogfx::StoreOp::Store;
            depth.initial_state = ogfx::ImageState::DepthStencil;
            depth.final_state = ogfx::ImageState::DepthStencil;
            depth.image_aspect = ogfx::ImageAspect::Depth;
            desc.render_pass_desc.attachments = {depth};
            desc.framebuffers_desc.clear();

            const std::filesystem::path shader_dir = "shaders";

            ogfx::ShaderDesc vertex{};
            vertex.stage = ogfx::ShaderStage::Vertex;
            vertex.entry_point = "VSMain";
            vertex.bytecode = load_shader(shader_dir / ("shadows/shadow_map.vert." OGRAPHICS_SHADER_FORMAT));
            desc.vertex_shader_desc = vertex;

            ogfx::ShaderDesc fragment{};
            fragment.stage = ogfx::ShaderStage::Fragment;
            fragment.entry_point = "PSMain";
            fragment.bytecode = load_shader(shader_dir / ("shadows/shadow_map.frag." OGRAPHICS_SHADER_FORMAT));
            desc.fragment_shader_desc = fragment;

            ogfx::InlineConstantRange vertex_constants{};
            vertex_constants.stages = ogfx::ShaderStageFlags::Vertex;
            vertex_constants.offset = 0;
            vertex_constants.size = sizeof(ShadowDrawConstants);

            desc.inline_constants_ranges.push_back(vertex_constants);

            ogfx::InlineConstantRange fragment_constants{};
            fragment_constants.stages = ogfx::ShaderStageFlags::Fragment;
            fragment_constants.offset = sizeof(ShadowDrawConstants);
            fragment_constants.size = sizeof(ShadowAlphaConstants);

            desc.inline_constants_ranges.push_back(fragment_constants);

            // Set 0: shared opaque material
            desc.resource_set_layouts_desc.push_back(material_layout<OpaqueMaterial>());

            desc.vertex_input = standard_vertex_layout();
            desc.input_assembly.topology = ogfx::PrimitiveTopology::TriangleList;
            desc.input_assembly.primitive_restart_enable = false;
            desc.rasterization.polygon_mode = ogfx::PolygonMode::Fill;
            desc.rasterization.cull_mode = ogfx::CullMode::None;
            desc.rasterization.front_face = ogfx::FrontFace::CounterClockwise;
            desc.multisampling.rasterization_samples = ogfx::SampleCount::Count1;
            desc.depth_stencil.depth_test_enable = true;
            desc.depth_stencil.depth_write_enable = true;
            desc.depth_stencil.depth_compare_op = ogfx::CompareOp::Less;
            desc.depth_stencil.stencil_test_enable = false;
            desc.color_blend.attachments.clear();

            desc.viewport.dynamic_viewport = true;
            desc.viewport.dynamic_scissor = true;
            ogfx::Viewport viewport{};
            viewport.width = 1.0f;
            viewport.height = 1.0f;
            viewport.max_depth = 1.0f;
            desc.viewport.viewports = {viewport};
            ogfx::Scissor scissor{};
            scissor.width = 1;
            scissor.height = 1;
            desc.viewport.scissors = {scissor};

            desc.width = 1;
            desc.height = 1;
            desc.clear_values = {{.type = ogfx::ClearValueType::DepthStencil, .depth = 1.0f, .stencil = 0}};
        });

    m_shadow_node->set_pre_execute(
        [this](orendergraph::RenderGraph& rg, ogfx::CommandBuffer& cmd,
               orendergraph::RenderGraphNode<orendergraph::RasterContext>&)
        {
            const bool freed_capacity = collect_retired_atlas_regions();
            const bool retry_requested = std::exchange(m_retry_pending, false);
            process_events(rg, freed_capacity || retry_requested);
            if (freed_capacity || retry_requested)
                compact_atlas();

            retire_empty_atlas_pages();
            collect_retired_atlas_pages(rg);

            initialize_atlas_fallback(rg, cmd);
            transition_all(rg, cmd, true);
        });

    m_shadow_node->set_execute(
        [this](orendergraph::RenderGraph& rg, ogfx::CommandBuffer& cmd,
               orendergraph::RenderGraphNode<orendergraph::RasterContext>&)
        {
            execute_shadow_passes(cmd);
            transition_all(rg, cmd, false);
        });

    m_shadow_node->set_post_execute(
        [](orendergraph::RenderGraph&, ogfx::CommandBuffer&,
           orendergraph::RenderGraphNode<orendergraph::RasterContext>&)
        {
            // All per-tile render passes are ended explicitly
        });
}

std::optional<ShadowLodCamera> ShadowMapGen::lod_camera() const
{
    ShadowLodCamera camera{};

    switch (m_desc.camera_type)
    {
    case CameraType::Perspective:
    {
        const auto* perspective = m_desc.components.get<PerspectiveCamera>(m_desc.camera);
        if (!perspective)
            return std::nullopt;

        camera.near_plane = perspective->proj.near_plane;
        camera.far_plane = perspective->proj.far_plane;

        break;
    }

    case CameraType::Orthographic:
    {
        const auto* orthogonal = m_desc.components.get<OrthogonalCamera>(m_desc.camera);
        if (!orthogonal)
            return std::nullopt;

        camera.near_plane = orthogonal->proj.near_plane;
        camera.far_plane = orthogonal->proj.far_plane;

        break;
    }

    default:
        return std::nullopt;
    }

    const CameraData data = m_desc.cameras.get_camera_data(m_desc.camera, m_desc.camera_type);
    camera.view = data.view;
    camera.projection = data.projection;

    const auto& swapchain = m_desc.graphics.swapchain();
    camera.width = swapchain.width();
    camera.height = swapchain.height();
    if (camera.width == 0 || camera.height == 0)
        return std::nullopt;

    return camera;
}

void ShadowMapGen::evaluate_local_shadow_lod(DirtyLights& spot_dirty, DirtyLights& point_dirty)
{
    const auto& atlas = m_atlases.settings();
    ShadowLodSettings settings = m_desc.lod_settings;
    const auto camera = settings.enabled ? lod_camera() : std::nullopt;
    if (!camera)
        settings.enabled = false;

    const auto evaluate =
        [&](Entity light, uint32_t configured_resolution, float extent, ShadowLodRegistry& registry, DirtyLights& dirty)
    {
        const uint32_t maximum = tile_resolution(configured_resolution, atlas);
        const uint32_t minimum = std::min(maximum, tile_resolution(settings.min_resolution, atlas));

        ShadowLodState& state = registry[light];
        const uint32_t previous = state.desired_resolution;
        const uint32_t desired = update_shadow_lod(state, settings, extent, minimum, maximum);

        if (desired != previous)
            dirty.insert(light);
    };

    // Spot lights
    for (Entity light : m_desc.components.entities_with<SpotShadow>())
    {
        const auto* shadow = m_desc.components.get<SpotShadow>(light);
        const auto* spot = m_desc.components.get<SpotLight>(light);
        if (!shadow || !spot)
            continue;

        float extent = 0.0f;
        if (camera)
        {
            const Matrix4& world = m_desc.transforms.get_world_matrix(light);
            extent = projected_spot_light_extent(*camera, world, spot->range, spot->outer_angle);
        }

        evaluate(light, shadow->map.resolution, extent, m_spot_lod, spot_dirty);
    }

    // Point lights
    for (Entity light : m_desc.components.entities_with<PointShadow>())
    {
        const auto* shadow = m_desc.components.get<PointShadow>(light);
        const auto* point = m_desc.components.get<PointLight>(light);
        if (!shadow || !point)
            continue;

        float extent = 0.0f;
        if (camera)
        {
            const Matrix4& world = m_desc.transforms.get_world_matrix(light);
            extent = projected_point_light_extent(*camera, Vector3(world[3]), point->range);
        }

        evaluate(light, shadow->map.resolution, extent, m_point_lod, point_dirty);
    }
}

uint32_t ShadowMapGen::local_shadow_resolution(const ShadowLodRegistry& registry, Entity light,
                                               uint32_t configured_resolution) const
{
    const auto it = registry.find(light);
    if (it != registry.end() && it->second.initialized)
        return it->second.desired_resolution;

    return tile_resolution(configured_resolution, m_atlases.settings());
}

void ShadowMapGen::prepare(AssetUsageContext& usage)
{
    m_bindings->collect();
    collect_shadow_casters(usage);
}

void ShadowMapGen::collect_shadow_casters(AssetUsageContext& usage)
{
    m_shadow_casters.clear();

    auto& assets = m_desc.graphics.assets();
    auto& context = m_shadow_node->context();

    for (Entity entity : m_desc.components.entities_with<ShadowCaster>())
    {
        const auto renderables = m_desc.components.get_derived<OpaqueRenderable>(entity);

        for (const OpaqueRenderable* renderable : renderables)
        {
            if (!renderable)
                continue;

            if (!renderable->mesh.is_valid())
                continue;

            const auto* metadata = assets.metadata(renderable->mesh);
            if (!metadata || !same_layout(metadata->vertex_input, standard_vertex_layout()))
                continue;
            const auto material_handle = renderable->opaque_material(assets);
            auto mesh = assets.acquire(renderable->mesh, usage);
            auto resolved = assets.acquire(material_handle, usage);
            const auto* material = resolved.get<OpaqueMaterial>();
            if (!mesh || !mesh.view->is_valid() || !resolved.usable() || !material)
                continue;
            const bool textured_mask = material->alpha_mask && material->base_color_texture.is_valid();
            const auto* material_set = bind_material<OpaqueMaterial>(
                *m_bindings, resolved, *context.resource_set_layouts.at(0), usage, m_material_sampler);
            if (!material_set)
                continue;

            ShadowCasterDraw draw{};
            draw.mesh = *mesh.view;
            draw.model = m_desc.transforms.get_world_matrix(entity);
            draw.material_set = material_set;

            draw.alpha_factor = material->base_color_factor.a;
            draw.alpha_cutoff = std::clamp(material->alpha_cutoff, 0.0f, 1.0f);

            if (material->alpha_mask)
                draw.flags |= alpha_mask_enabled;

            if (textured_mask)
                draw.flags |= has_base_color;

            m_shadow_casters.push_back(std::move(draw));
        }
    }
}

} // namespace omega
