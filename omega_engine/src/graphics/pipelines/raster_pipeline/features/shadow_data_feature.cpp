#include <omega/graphics/pipelines/raster_pipeline/features/shadow_data_feature.hpp>
#include <omega/graphics/pipelines/raster_pipeline/features/shadow_map_gen.hpp>

#include <orenderer/render_feature_context.hpp>
#include <orendergraph/render_graph.hpp>

#include <ogfx/command_buffer.hpp>
#include <ogfx/resource_allocator.hpp>
#include <ogfx/sampler.hpp>

#include <omega/core/component/component_system.hpp>
#include <omega/core/event/event_system.hpp>
#include <omega/graphics/graphics_system.hpp>

#include <algorithm>
#include <cassert>
#include <cmath>
#include <stdexcept>
#include <utility>

namespace omega
{

namespace
{

orendergraph::BufferBinding buffer_binding(uint32_t binding, const DynamicBuffer& buffer)
{
    orendergraph::BufferBinding result{};
    result.binding = binding;
    result.buffer = buffer.get_handle();
    result.offset = 0;
    result.range = buffer.get_capacity();

    return result;
}

orendergraph::ResourceWriteDesc single_buffer_write(uint32_t set_index, const orendergraph::BufferBinding& binding)
{
    orendergraph::ResourceWriteDesc write{};
    write.resource_set_idx = set_index;
    write.write_info.buffers = {binding};

    return write;
}

orendergraph::ImageBinding atlas_binding(uint32_t index, orendergraph::ResourceHandle<ogfx::ImageView> view)
{
    orendergraph::ImageBinding result{};
    result.binding = 0;
    result.array_element = index;
    result.image_view = view;
    result.image_state = ogfx::ImageState::ShaderRead;

    return result;
}

} // namespace

ShadowDataFeature::ShadowDataFeature(const ShadowDataFeatureDesc& desc)
    : m_desc(desc), m_directional_light_events(desc.graphics.max_frames_in_flight()),
      m_point_light_events(desc.graphics.max_frames_in_flight()),
      m_spot_light_events(desc.graphics.max_frames_in_flight()),
      m_directional_shadow_events(desc.graphics.max_frames_in_flight()),
      m_spot_shadow_events(desc.graphics.max_frames_in_flight()),
      m_point_shadow_events(desc.graphics.max_frames_in_flight())
{
}

void ShadowDataFeature::build(orenderer::RenderFeatureContext& ctx)
{
    orendergraph::RenderGraph& rg = ctx.render_graph();

    validate_shadow_limits(rg);
    create_resource_layouts();
    create_frame_resources(rg);
    create_resources(rg);
    add_node(rg);
}

void ShadowDataFeature::validate_shadow_limits(orendergraph::RenderGraph& rg)
{
    const auto& limits = rg.device().resource_limits();
    const uint32_t maximum = std::min(limits.max_per_stage_sampled_images, limits.max_resource_set_sampled_images);
    const uint32_t requested = m_desc.shadows.atlas_settings().max_atlases;
    if (requested == 0 || requested > maximum)
    {
        throw std::runtime_error("Shadow atlas page count exceeds sampled-image descriptor limits");
    }

    m_max_atlas_descriptors = requested;
}

void ShadowDataFeature::create_frame_resources(orendergraph::RenderGraph& rg)
{
    const uint32_t count = m_desc.graphics.max_frames_in_flight();
    m_frame_resources.reserve(count);

    auto make_buffer = [&rg](DynamicBuffer& buffer, uint64_t initial_size)
    {
        ogfx::BufferDesc desc{};
        desc.size = initial_size;
        desc.usage = ogfx::BufferUsage::Storage;
        desc.memory_properties = ogfx::MemoryProperty::HostVisible | ogfx::MemoryProperty::HostCoherent;

        if (!buffer.create(rg, desc))
        {
            throw std::runtime_error("Failed to create GPU shadow view buffer");
        }
    };

    for (uint32_t i = 0; i < count; ++i)
    {
        m_frame_resources.emplace_back(m_desc.components);

        FrameResources& frame = m_frame_resources.back();

        frame.directional_shadow_lookup.create(rg);
        frame.spot_shadow_lookup.create(rg);
        frame.point_shadow_lookup.create(rg);

        frame.directional_shadows.create(rg);
        frame.spot_shadows.create(rg);
        frame.point_shadows.create(rg);

        make_buffer(frame.shadow_views, sizeof(GpuAtlasShadowView));

        frame.atlas_bindings.resize(m_max_atlas_descriptors);
    }
}

void ShadowDataFeature::create_resources(orendergraph::RenderGraph& rg)
{
    ogfx::SamplerDesc compare{};
    compare.min_filter = ogfx::Filter::Linear;
    compare.mag_filter = ogfx::Filter::Linear;
    compare.mip_filter = ogfx::MipmapFilter::Linear;
    compare.address_u = ogfx::AddressMode::ClampToEdge;
    compare.address_v = ogfx::AddressMode::ClampToEdge;
    compare.address_w = ogfx::AddressMode::ClampToEdge;
    compare.compare_enable = true;
    compare.compare_op = ogfx::CompareOp::LessOrEqual;

    m_shadow_sampler = rg.create_resource<ogfx::Sampler>(compare);

    ogfx::SamplerDesc raw = compare;
    raw.min_filter = ogfx::Filter::Nearest;
    raw.mag_filter = ogfx::Filter::Nearest;
    raw.compare_enable = false;

    m_shadow_depth_sampler = rg.create_resource<ogfx::Sampler>(raw);
}

void ShadowDataFeature::create_resource_layouts()
{
    m_shadow_data_layout_desc = {};
    m_atlas_layout_desc = {};

    constexpr auto stages = ogfx::ShaderStageFlags::Fragment | ogfx::ShaderStageFlags::Compute;

    // Layout 0: shadow metadata, lookups, samplers and views
    for (uint32_t binding = 0; binding <= 8; ++binding)
    {
        ogfx::ResourceBindingDesc desc{};
        desc.binding = binding;
        desc.type = (binding == 6 || binding == 7) ? ogfx::ResourceType::Sampler : ogfx::ResourceType::StorageBuffer;
        desc.stages = stages;

        m_shadow_data_layout_desc.bindings.push_back(desc);
    }

    // Layout 1: physical atlas pages
    ogfx::ResourceBindingDesc pages{};
    pages.binding = 0;
    pages.type = ogfx::ResourceType::SampledTexture;
    pages.array_count = m_max_atlas_descriptors;
    pages.stages = stages;

    m_atlas_layout_desc.bindings.push_back(pages);
}

void ShadowDataFeature::describe_resource_sets(orendergraph::ResourceSetContext::Desc& desc)
{
    desc.resource_set_layouts_desc.push_back(m_shadow_data_layout_desc);
    desc.resource_set_layouts_desc.push_back(m_atlas_layout_desc);

    const auto fallback = m_desc.shadows.fallback_view(ShadowMapType::Directional);
    if (!fallback.is_valid())
    {
        throw std::runtime_error("ShadowMapGen must be built before ShadowDataFeature");
    }

    uint32_t index = 0;

    for (FrameResources& frame : m_frame_resources)
    {
        // Layout 0: per-frame shadow metadata
        orendergraph::ResourceSetDesc data_set{};
        data_set.resource_set_layout_idx = 0;

        desc.resource_sets_desc.push_back(data_set);

        frame.shadow_data_set_index = index++;

        const auto directional = buffer_binding(0, frame.directional_shadows.get_buffer());
        const auto spot = buffer_binding(1, frame.spot_shadows.get_buffer());
        const auto point = buffer_binding(2, frame.point_shadows.get_buffer());

        const auto directional_lookup = buffer_binding(3, frame.directional_shadow_lookup.get_buffer());
        const auto spot_lookup = buffer_binding(4, frame.spot_shadow_lookup.get_buffer());
        const auto point_lookup = buffer_binding(5, frame.point_shadow_lookup.get_buffer());

        const auto views = buffer_binding(8, frame.shadow_views);

        frame.directional_shadow_write = single_buffer_write(frame.shadow_data_set_index, directional);
        frame.spot_shadow_write = single_buffer_write(frame.shadow_data_set_index, spot);
        frame.point_shadow_write = single_buffer_write(frame.shadow_data_set_index, point);
        
        frame.directional_lookup_write = single_buffer_write(frame.shadow_data_set_index, directional_lookup);
        frame.spot_lookup_write = single_buffer_write(frame.shadow_data_set_index, spot_lookup);
        frame.point_lookup_write = single_buffer_write(frame.shadow_data_set_index, point_lookup);

        frame.shadow_views_write = single_buffer_write(frame.shadow_data_set_index, views);

        orendergraph::SamplerBinding comparison_sampler{};
        comparison_sampler.binding = 6;
        comparison_sampler.sampler = m_shadow_sampler;

        orendergraph::SamplerBinding depth_sampler{};
        depth_sampler.binding = 7;
        depth_sampler.sampler = m_shadow_depth_sampler;

        orendergraph::ResourceWriteDesc data_write{};
        data_write.resource_set_idx = frame.shadow_data_set_index;

        data_write.write_info.buffers = {directional, spot, point, 
                                         directional_lookup, spot_lookup, point_lookup, 
                                         views};

        data_write.write_info.samplers = {comparison_sampler, depth_sampler};

        desc.resource_writes_desc.push_back(data_write);

        // Layout 1: fixed-size atlas descriptor array
        orendergraph::ResourceSetDesc atlas_set{};
        atlas_set.resource_set_layout_idx = 1;

        desc.resource_sets_desc.push_back(atlas_set);

        frame.atlas_set_index = index++;

        orendergraph::ResourceWriteDesc atlas_write{};
        atlas_write.resource_set_idx = frame.atlas_set_index;
        atlas_write.write_info.textures.reserve(m_max_atlas_descriptors);
        for (uint32_t i = 0; i < m_max_atlas_descriptors; ++i)
        {
            atlas_write.write_info.textures.push_back(atlas_binding(i, fallback));
        }

        desc.resource_writes_desc.push_back(atlas_write);
    }
}

void ShadowDataFeature::add_node(orendergraph::RenderGraph& rg)
{
    m_node = rg.add_node<orendergraph::ResourceSetContext>(
        "Shadow Data", [this](orendergraph::RenderGraph&, orendergraph::ResourceSetContext::Desc& desc)
        { describe_resource_sets(desc); });

    m_node->set_pre_execute([this](orendergraph::RenderGraph& graph, ogfx::CommandBuffer& cmd,
                                   orendergraph::RenderGraphNode<orendergraph::ResourceSetContext>& node)
                            { pre_execute(graph, cmd, node); });
}

void ShadowDataFeature::pre_execute(orendergraph::RenderGraph& rg, ogfx::CommandBuffer& cmd,
                                    orendergraph::RenderGraphNode<orendergraph::ResourceSetContext>& node)
{
    const uint32_t frame_index = m_desc.graphics.current_frame();
    FrameResources& frame = m_frame_resources[frame_index];

    m_directional_light_events.capture(m_desc.events);
    m_point_light_events.capture(m_desc.events);
    m_spot_light_events.capture(m_desc.events);

    update_shadows(rg, frame);

    m_directional_light_events.clear(frame_index);
    m_point_light_events.clear(frame_index);
    m_spot_light_events.clear(frame_index);

    m_directional_shadow_events.clear(frame_index);
    m_spot_shadow_events.clear(frame_index);
    m_point_shadow_events.clear(frame_index);

    orendergraph::NodePreExecute<orendergraph::ResourceSetContext>::execute(rg, cmd, node);
}

ogfx::ResourceSet* ShadowDataFeature::shadow_data_set(uint32_t frame_index) const
{
    assert(m_node);
    assert(frame_index < m_frame_resources.size());

    const FrameResources& frame = m_frame_resources[frame_index];
    return m_node->context().resource_sets[frame.shadow_data_set_index];
}

ogfx::ResourceSet* ShadowDataFeature::atlas_set(uint32_t frame_index) const
{
    assert(m_node);
    assert(frame_index < m_frame_resources.size());

    const FrameResources& frame = m_frame_resources[frame_index];
    return m_node->context().resource_sets[frame.atlas_set_index];
}

void ShadowDataFeature::update_atlas_descriptors(orendergraph::RenderGraph& rg, FrameResources& frame)
{
    const auto fallback = m_desc.shadows.fallback_view(ShadowMapType::Directional);
    const auto pages = m_desc.shadows.atlas_pages();
    const uint32_t maximum = m_max_atlas_descriptors;

    std::vector<FrameResources::PageBinding> desired(maximum);
    for (const auto& page : pages)
    {
        if (page.handle.index >= maximum)
            throw std::runtime_error("Shadow atlas page index is outside PBR descriptor array");

        if (!page.sampled_view.is_valid())
            throw std::runtime_error("Shadow atlas page has an invalid sampled view");

        desired[page.handle.index] = {page.handle.generation, page.sampled_view};
    }

    orendergraph::ResourceWriteDesc write{};
    write.resource_set_idx = frame.atlas_set_index;
    for (uint32_t i = 0; i < maximum; ++i)
    {
        const auto& wanted = desired[i];
        const auto& current = frame.atlas_bindings[i];
        if (wanted.generation == current.generation && wanted.view == current.view)
            continue;

        write.write_info.textures.push_back(atlas_binding(i, wanted.view.is_valid() ? wanted.view : fallback));
    }

    if (!write.write_info.textures.empty())
        m_node->context().update_resource_set(rg, write);

    frame.atlas_bindings = std::move(desired);
}

void ShadowDataFeature::synchronize_shadow_range(FrameResources& frame, ShadowMapType type, Entity light)
{
    uint32_t count = 0;

    switch (type)
    {
    case ShadowMapType::Directional:
        if (m_desc.components.get<DirectionalLight>(light) && m_desc.components.get<DirectionalShadow>(light))
            count = m_desc.shadows.view_count(type, light);

        break;

    case ShadowMapType::Spot:
        if (m_desc.components.get<SpotLight>(light) && m_desc.components.get<SpotShadow>(light))
            count = m_desc.shadows.view_count(type, light);

        break;

    case ShadowMapType::Point:
        if (m_desc.components.get<PointLight>(light) && m_desc.components.get<PointShadow>(light))
            count = m_desc.shadows.view_count(type, light);

        break;
    }

    if (count == 0)
    {
        frame.shadow_view_ranges.release(type, light);
        return;
    }

    if (!frame.shadow_view_ranges.acquire(type, light, count))
        throw std::runtime_error("Shadow view metadata capacity exhausted");
}

GpuAtlasShadowView ShadowDataFeature::make_gpu_shadow_view(ShadowMapType type, Entity light, uint32_t view_index) const
{
    const auto view = m_desc.shadows.shadow_view(type, light, view_index);
    if (!view)
        throw std::logic_error("Missing shadow atlas view");

    const auto page = m_desc.shadows.atlas_page(view->placement.handle.page);
    if (!page || page->handle.index >= m_max_atlas_descriptors || page->resolution == 0)
        throw std::logic_error("Invalid shadow atlas page");

    const auto& tile = view->placement.tile;
    const float inverse_atlas = 1.0f / static_cast<float>(page->resolution);

    GpuAtlasShadowView gpu{};

    gpu.view_projection = view->view_projection;
    gpu.atlas_uv =
        Vector4(tile.x * inverse_atlas, tile.y * inverse_atlas, tile.size * inverse_atlas, tile.size * inverse_atlas);
    gpu.distances.w = static_cast<float>(view->resolution);
    gpu.indices = {page->handle.index, static_cast<uint32_t>(type), view_index, 0u};

    switch (type)
    {
    case ShadowMapType::Directional:
    {
        const auto* cascade = m_desc.shadows.cascade_info(light, view_index);
        if (!cascade)
            throw std::logic_error("Missing directional cascade metadata");

        gpu.distances = Vector4(cascade->cascade.near_distance, cascade->cascade.far_distance,
                                cascade->cascade.render_far_distance, static_cast<float>(view->resolution));

        gpu.projection_parameters = Vector4(cascade->projection.near_plane, cascade->projection.far_plane,
                                            1.0f / (2.0f * cascade->projection.half_extent), 0.0f);

        break;
    }

    case ShadowMapType::Spot:
    {
        const auto* spot = m_desc.components.get<SpotLight>(light);
        const auto* shadow = m_desc.components.get<SpotShadow>(light);
        if (!spot || !shadow)
            throw std::logic_error("Missing spot light or shadow component");

        const float near_plane = std::max(shadow->near_plane, 0.001f);
        const float far_plane = std::max(spot->range, near_plane + 0.01f);
        const float projection_scale = 0.5f / std::tan(spot->outer_angle * 0.5f);
        gpu.projection_parameters = Vector4(near_plane, far_plane, projection_scale, 0.0f);

        break;
    }

    case ShadowMapType::Point:
    {
        const auto* point = m_desc.components.get<PointLight>(light);
        const auto* shadow = m_desc.components.get<PointShadow>(light);
        if (!point || !shadow)
            throw std::logic_error("Missing point light or shadow component");

        const float near_plane = std::max(shadow->near_plane, 0.001f);
        const float far_plane = std::max(point->range, near_plane + 0.01f);
        gpu.projection_parameters = Vector4(near_plane, far_plane, 0.0f, 0.0f);

        break;
    }

    default:
        throw std::logic_error("Invalid shadow map type");
    }

    return gpu;
}

void ShadowDataFeature::upload_shadow_views(orendergraph::RenderGraph& rg, FrameResources& frame,
                                            const std::unordered_set<ShadowViewOwner, ShadowViewOwnerHash>& dirty,
                                            bool full_snapshot)
{
    const uint64_t required_size = std::max<uint64_t>(
        sizeof(GpuAtlasShadowView), uint64_t(frame.shadow_view_ranges.capacity()) * sizeof(GpuAtlasShadowView));
    const uint64_t previous_capacity = frame.shadow_views.get_capacity();
    if (!frame.shadow_views.ensure_capacity(rg, required_size))
    {
        throw std::runtime_error("Unable to grow shadow view GPU buffer");
    }

    const bool resized = frame.shadow_views.get_capacity() != previous_capacity;
    if (resized)
    {
        auto& write = frame.shadow_views_write;
        write.write_info.buffers[0].buffer = frame.shadow_views.get_handle();
        write.write_info.buffers[0].range = frame.shadow_views.get_capacity();
        m_node->context().update_resource_set(rg, write);
    }

    auto write_light = [&](ShadowMapType type, Entity entity)
    {
        const auto range = frame.shadow_view_ranges.find(type, entity);
        if (!range)
            return;

        std::vector<GpuAtlasShadowView> views;
        views.reserve(range->count);
        for (uint32_t j = 0; j < range->count; ++j)
        {
            views.push_back(make_gpu_shadow_view(type, entity, j));
        }

        ogfx::BufferWriteInfo write{};
        write.offset = uint64_t(range->first) * sizeof(GpuAtlasShadowView);
        write.size = uint64_t(range->count) * sizeof(GpuAtlasShadowView);
        write.data = views.data();

        rg.get_resource(frame.shadow_views.get_handle())->write(write);
    };

    if (full_snapshot || resized)
    {
        for (Entity entity : m_desc.components.entities_with<DirectionalShadow>())
            write_light(ShadowMapType::Directional, entity);

        for (Entity entity : m_desc.components.entities_with<SpotShadow>())
            write_light(ShadowMapType::Spot, entity);

        for (Entity entity : m_desc.components.entities_with<PointShadow>())
            write_light(ShadowMapType::Point, entity);

        return;
    }

    for (const ShadowViewOwner& owner : dirty)
    {
        write_light(owner.type, owner.light);
    }
}

void ShadowDataFeature::update_shadows(orendergraph::RenderGraph& rg, FrameResources& frame)
{
    auto header_mapper = [this, &frame](ShadowMapType type)
    {
        return [this, &frame, type](const auto& shadow, Entity entity) -> GpuAtlasShadowHeader
        {
            const auto range = frame.shadow_view_ranges.find(type, entity);
            if (!range)
                return {};

            return make_shadow_header(shadow, range->first, range->count);
        };
    };

    auto lookup_mapper = [this, &frame](ShadowMapType type)
    {
        return [this, &frame, type](const auto&, Entity entity) -> GpuAtlasShadowLookup
        {
            GpuAtlasShadowLookup lookup{};
            if (!frame.shadow_view_ranges.find(type, entity))
                return lookup;

            switch (type)
            {
            case ShadowMapType::Directional:
                if (m_desc.components.get<DirectionalShadow>(entity))
                    lookup.data_index = m_desc.components.get_storage<DirectionalShadow>().get_index(entity);

                break;

            case ShadowMapType::Spot:
                if (m_desc.components.get<SpotShadow>(entity))
                    lookup.data_index = m_desc.components.get_storage<SpotShadow>().get_index(entity);

                break;

            case ShadowMapType::Point:
                if (m_desc.components.get<PointShadow>(entity))
                    lookup.data_index = m_desc.components.get_storage<PointShadow>().get_index(entity);

                break;
            }

            return lookup;
        };
    };

    const uint32_t frame_index = m_desc.graphics.current_frame();

    m_directional_shadow_events.capture(m_desc.events);
    m_spot_shadow_events.capture(m_desc.events);
    m_point_shadow_events.capture(m_desc.events);

    const auto& directional_events = m_directional_shadow_events.get_events(frame_index);
    const auto& spot_events = m_spot_shadow_events.get_events(frame_index);
    const auto& point_events = m_point_shadow_events.get_events(frame_index);

    const auto& directional_light_events = m_directional_light_events.get_events(frame_index);
    const auto& spot_light_events = m_spot_light_events.get_events(frame_index);
    const auto& point_light_events = m_point_light_events.get_events(frame_index);

    const auto batch = m_desc.shadows.changes_since(frame.last_shadow_change_sequence);
    const bool full_snapshot = !frame.shadows_initialized || batch.requires_snapshot;

    using OwnerSet = std::unordered_set<ShadowViewOwner, ShadowViewOwnerHash>;

    OwnerSet affected;
    OwnerSet dirty_views;
    OwnerSet refresh_headers;
    OwnerSet refresh_lookups;

    auto collect_shadow_removals = [&](const auto& events, ShadowMapType type, const auto& storage)
    {
        for (const auto& event : events)
        {
            if (event.type != ComponentEventType::Removed)
                continue;

            refresh_lookups.insert({type, event.entity});

            const uint32_t index = event.swap_info.new_index;
            if (index < storage.size())
            {
                refresh_lookups.insert({type, storage.entity_at(index)});
            }
        }
    };

    collect_shadow_removals(directional_events, ShadowMapType::Directional, m_desc.components.get_storage<DirectionalShadow>());
    collect_shadow_removals(spot_events, ShadowMapType::Spot, m_desc.components.get_storage<SpotShadow>());
    collect_shadow_removals(point_events, ShadowMapType::Point, m_desc.components.get_storage<PointShadow>());

    bool atlas_pages_changed = full_snapshot;

    for (const ShadowChange& change : batch.changes)
    {
        switch (change.kind)
        {
        case ShadowChangeKind::LightUpdated:
        case ShadowChangeKind::LightRemoved:
        {
            const ShadowViewOwner owner{change.light_type, change.light};

            affected.insert(owner);
            dirty_views.insert(owner);
            break;
        }

        case ShadowChangeKind::PageCreated:
        case ShadowChangeKind::PageRemoved:
            atlas_pages_changed = true;
            break;
        }
    }

    const bool has_component_events = !directional_events.empty() || !spot_events.empty() || !point_events.empty() ||
                                      !directional_light_events.empty() || !spot_light_events.empty() ||
                                      !point_light_events.empty();

    if (!full_snapshot && batch.changes.empty() && !has_component_events)
    {
        return;
    }

    // A snapshot rebuilds the range table from the current ECS state
    if (full_snapshot)
    {
        frame.shadow_view_ranges = ShadowViewRangeTable{};

        for (Entity e : m_desc.components.entities_with<DirectionalShadow>())
            affected.insert({ShadowMapType::Directional, e});

        for (Entity e : m_desc.components.entities_with<SpotShadow>())
            affected.insert({ShadowMapType::Spot, e});

        for (Entity e : m_desc.components.entities_with<PointShadow>())
            affected.insert({ShadowMapType::Point, e});
    }

    // Synchronize allocation metadata
    for (const ShadowViewOwner& owner : affected)
    {
        const auto previous = frame.shadow_view_ranges.find(owner.type, owner.light);
        synchronize_shadow_range(frame, owner.type, owner.light);
        const auto current = frame.shadow_view_ranges.find(owner.type, owner.light);

        const bool availability_changed = previous.has_value() != current.has_value();
        const bool range_changed = availability_changed ||
                                   (previous && current && (previous->first != current->first || previous->count != current->count));
        if (range_changed)
        {
            dirty_views.insert(owner);
            refresh_headers.insert(owner);
        }

        if (availability_changed)
            refresh_lookups.insert(owner);
    }

    upload_shadow_views(rg, frame, dirty_views, full_snapshot);

    auto process_component_buffer = [&](auto& component_buffer, auto& descriptor, const auto& events, auto&& mapper)
    {
        const bool resized = component_buffer.process_frame(rg, events, mapper, full_snapshot);
        if (resized)
        {
            const auto& buffer = component_buffer.get_buffer();
            descriptor.write_info.buffers[0].buffer = buffer.get_handle();
            descriptor.write_info.buffers[0].range = buffer.get_capacity();
            m_node->context().update_resource_set(rg, descriptor);
        }
    };

    process_component_buffer(frame.directional_shadows, frame.directional_shadow_write, directional_events,
                             header_mapper(ShadowMapType::Directional));

    process_component_buffer(frame.spot_shadows, frame.spot_shadow_write, spot_events,
                             header_mapper(ShadowMapType::Spot));

    process_component_buffer(frame.point_shadows, frame.point_shadow_write, point_events,
                             header_mapper(ShadowMapType::Point));

    auto has_shadow_component_event = [&](const ShadowViewOwner& owner)
    {
        auto contains_entity = [&](const auto& events)
        {
            return std::any_of(events.begin(), events.end(), [&](const auto& event)
                               { return event.entity == owner.light && event.type != ComponentEventType::Removed; });
        };

        switch (owner.type)
        {
        case ShadowMapType::Directional:
            return contains_entity(directional_events);

        case ShadowMapType::Spot:
            return contains_entity(spot_events);

        case ShadowMapType::Point:
            return contains_entity(point_events);
        }

        return false;
    };

    if (!full_snapshot)
    {
        for (const ShadowViewOwner& owner : refresh_headers)
        {
            if (has_shadow_component_event(owner))
                continue;

            switch (owner.type)
            {
            case ShadowMapType::Directional:
                frame.directional_shadows.write_component(owner.light, rg, header_mapper(ShadowMapType::Directional));
                break;

            case ShadowMapType::Spot:
                frame.spot_shadows.write_component(owner.light, rg, header_mapper(ShadowMapType::Spot));
                break;

            case ShadowMapType::Point:
                frame.point_shadows.write_component(owner.light, rg, header_mapper(ShadowMapType::Point));
                break;
            }
        }
    }

    process_component_buffer(frame.directional_shadow_lookup, frame.directional_lookup_write, directional_light_events,
                             lookup_mapper(ShadowMapType::Directional));
    process_component_buffer(frame.spot_shadow_lookup, frame.spot_lookup_write, spot_light_events,
                             lookup_mapper(ShadowMapType::Spot));
    process_component_buffer(frame.point_shadow_lookup, frame.point_lookup_write, point_light_events,
                             lookup_mapper(ShadowMapType::Point));

    if (!full_snapshot)
    {
        for (const ShadowViewOwner& owner : refresh_lookups)
        {
            switch (owner.type)
            {
            case ShadowMapType::Directional:
                frame.directional_shadow_lookup.write_component(owner.light, rg,
                                                                lookup_mapper(ShadowMapType::Directional));
                break;

            case ShadowMapType::Spot:
                frame.spot_shadow_lookup.write_component(owner.light, rg, lookup_mapper(ShadowMapType::Spot));
                break;

            case ShadowMapType::Point:
                frame.point_shadow_lookup.write_component(owner.light, rg, lookup_mapper(ShadowMapType::Point));
                break;
            }
        }
    }

    if (atlas_pages_changed)
        update_atlas_descriptors(rg, frame);

    frame.last_shadow_change_sequence = batch.latest_sequence;
    frame.shadows_initialized = true;

    // Keep journal entries until every frame-in-flight resource has processed them
    const bool all_initialized = std::all_of(m_frame_resources.begin(), m_frame_resources.end(),
                                             [](const FrameResources& value) { return value.shadows_initialized; });

    if (all_initialized)
    {
        uint64_t minimum = frame.last_shadow_change_sequence;
        for (const FrameResources& value : m_frame_resources)
        {
            minimum = std::min(minimum, value.last_shadow_change_sequence);
        }

        m_desc.shadows.prune_changes_through(minimum);
    }
}

} // namespace omega