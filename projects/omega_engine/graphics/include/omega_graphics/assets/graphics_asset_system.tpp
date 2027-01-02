#ifndef OMEGA_GRAPHICS_ASSET_SYSTEM_TPP
#define OMEGA_GRAPHICS_ASSET_SYSTEM_TPP

#include <algorithm>
#include <limits>
#include <stdexcept>
#include <utility>
#include <type_traits>

namespace omega
{
template <typename TCallback> void GraphicsAssetSystem::for_each_stream(TCallback&& f)
{
    m_meshes.for_each(f);
    m_textures.for_each(f);
}

template <typename TCallback> void GraphicsAssetSystem::for_each_stream(TCallback&& f) const
{
    m_meshes.for_each(f);
    m_textures.for_each(f);
}

template <typename TCallback> void GraphicsAssetSystem::for_each_mesh(TCallback&& f) const
{
    m_meshes.for_each(
        [&](const MeshRecord& r)
        {
            if (r.info.listed)
                f(MeshHandle{r.info.id.index, r.info.id.generation}, r.info, r.metadata);
        });
}
template <typename TCallback> void GraphicsAssetSystem::for_each_texture(TCallback&& f) const
{
    m_textures.for_each(
        [&](const TextureRecord& r)
        {
            if (r.info.listed)
                f(TextureHandle{r.info.id.index, r.info.id.generation}, r.info, r.metadata);
        });
}

template <typename T, typename TCallback> void GraphicsAssetSystem::for_each_material(TCallback&& f) const
{
    if (const auto* pool = find_material_pool<T>())
    {
        pool->for_each(
            [&](const MaterialRecord<T>& r)
            {
                if (r.info.listed)
                    f(MaterialHandle<T>{r.info.id.index, r.info.id.generation}, r.info, r.value);
            });
    }
}

template <typename T> auto GraphicsAssetSystem::material_pool() -> MaterialPool<T>&
{
    auto type = std::type_index(typeid(MaterialHandle<T>));
    auto it = m_materials.find(type);
    if (it == m_materials.end())
        it = m_materials.emplace(type, std::make_unique<MaterialPool<T>>()).first;

    return static_cast<MaterialPool<T>&>(*it->second);
}
template <typename T> auto GraphicsAssetSystem::find_material_pool() const -> const MaterialPool<T>*
{
    auto it = m_materials.find(typeid(MaterialHandle<T>));
    return it == m_materials.end() ? nullptr : static_cast<const MaterialPool<T>*>(it->second.get());
}

template <typename T> void GraphicsAssetSystem::register_material_type()
{
    (void)material_pool<T>();
}

template <typename T> const T* GraphicsAssetSystem::get(MaterialHandle<T> h) const
{
    auto* pool = find_material_pool<T>();
    const auto* record = pool ? pool->get(h) : nullptr;
    return record ? &record->value : nullptr;
}

template <typename T> std::vector<ErasedHandle> GraphicsAssetSystem::dependencies(const T& value) const
{
    std::vector<ErasedHandle> result;
    auto append = [&](auto handle)
    {
        if (handle.is_valid())
            result.push_back(ErasedHandle::from(handle));
    };

    for (const auto& slot : MaterialTraits<T>::texture_slots(value))
    {
        append(slot.texture);
        append(slot.fallback.texture);
    }

    MaterialTraits<T>::visit_materials(value, append);
    return result;
}

template <typename TRecord> AssetAvailability GraphicsAssetSystem::availability(const TRecord& r)
{
    if (r.info.gpu_resident)
        return AssetAvailability::Ready;

    if (r.info.gpu_job == AssetJobState::Failed)
        return AssetAvailability::Failed;

    if (!r.cpu && !r.source.supports_ranges() && r.info.cpu_job == AssetJobState::Failed)
    {
        return AssetAvailability::Failed;
    }

    return AssetAvailability::Pending;
}

template <typename T>
T GraphicsAssetSystem::track_acquisition(ErasedHandle id, AssetConsumer consumer, T result, bool cpu)
{
    if (consumer != typeid(void))
    {
        auto& usage = m_current_usage[id][consumer];
        auto& stats = cpu ? usage.cpu : usage.gpu;
        stats.record(result.availability);
    }

    return result;
}

template <typename TRecord> AssetStreamingInfo GraphicsAssetSystem::describe_streaming(const TRecord& r)
{
    AssetStreamingInfo result;
    result.payload_bytes = r.metadata.payload_bytes;
    result.range_readable = r.source.supports_ranges();
    result.resident = static_cast<bool>(r.gpu);

    if (r.gpu)
    {
        result.submitted_bytes = result.payload_bytes;
        result.destination_bytes = r.gpu->bytes;
        result.has_destination = true;
    }
    else if (r.uploading)
    {
        const auto& cursor = r.uploading->cursor;

        result.has_destination = true;
        result.destination_bytes = r.uploading->destination->bytes;
        result.submission_pending = !r.upload_token.complete();

        // Every region preceding the cursor has
        // already been submitted
        for (size_t i = 0; i < cursor.region; ++i)
        {
            if constexpr (std::is_same_v<typename TRecord::Payload, MeshAsset>)
            {
                result.submitted_bytes += r.metadata.region_size(i);
            }
            else
            {
                const auto region = r.metadata.upload_order.at(i);

                result.submitted_bytes += r.metadata.region_size(region);
            }
        }

        // Include progress within the current region
        result.submitted_bytes += cursor.offset;
    }

    for (const auto& read : r.reads)
    {
        result.read_ahead_bytes += read->plan.source_bytes;

        if (read->ready() && !read->error && !read->cancelled.load(std::memory_order_relaxed))
        {
            result.ready_bytes += read->plan.source_bytes;
        }
    }

    return result;
}

template <typename T> MaterialHandle<T> GraphicsAssetSystem::create(T value, AssetOptions options)
{
    auto& pool = material_pool<T>();
    auto record = std::make_unique<MaterialRecord<T>>();
    record->value = std::move(value);
    record->info.options = std::move(options);
    record->info.cpu_resident = true;
    record->info.cpu_bytes = sizeof(T);
    auto deps = dependencies(record->value);
    auto handle = pool.insert(std::move(record));

    try
    {
        if (!change_dependencies(*pool.get(handle), std::move(deps)))
            throw std::invalid_argument("Invalid material dependencies");
    }
    catch (...)
    {
        pool.erase(ErasedHandle::from(handle));
        throw;
    }

    return handle;
}
template <typename T> bool GraphicsAssetSystem::replace(MaterialHandle<T> h, T value)
{
    auto* record = material_pool<T>().get(h);
    if (!record)
        return false;

    // Committing the replacement
    // must not fail after changing logical dependency counts
    static_assert(std::is_nothrow_move_assignable_v<T>);
    if (!change_dependencies(*record, dependencies(value)))
        return false;

    record->value = std::move(value);
    ++record->info.revision;
    return true;
}
template <typename T> void GraphicsAssetSystem::set_default_material(MaterialHandle<T> handle)
{
    const auto type = std::type_index(typeid(MaterialHandle<T>));
    const auto id = ErasedHandle::from(handle);
    auto old = m_default_materials.find(type);
    if (old != m_default_materials.end() && old->second == id)
        return;

    if (handle.is_valid() && !retain(id))
        throw std::invalid_argument("Invalid default material");

    if (old != m_default_materials.end())
    {
        release(old->second);
        if (handle.is_valid())
            old->second = id;
        else
            m_default_materials.erase(old);
    }
    else if (handle.is_valid())
    {
        try
        {
            m_default_materials.emplace(type, id);
        }
        catch (...)
        {
            release(id);
            throw;
        }
    }
}

template <typename T>
ResolvedMaterial GraphicsAssetSystem::acquire(MaterialHandle<T> handle, AssetUsageContext& ctx, AssetRequest request)
{
    return resolve_material(handle, ctx, request, request.allow_fallback);
}

template <typename T>
const ResolvedMaterial& GraphicsAssetSystem::MaterialBatch::resolve(MaterialHandle<T> handle, bool allow_default)
{
    const auto id = ErasedHandle::from(handle);

    // Only missing roots may substitute a default
    // Dependencies must stay strict
    auto& results = allow_default && !m_assets.inspect(id) ? m_missing_roots : m_results;

    if (const auto it = results.find(id); it != results.end())
    {
        return it->second;
    }

    auto result = m_assets.resolve_material(handle, m_usage, m_request, allow_default, this);

    return results.emplace(id, std::move(result)).first->second;
}

template <typename T>
ResolvedMaterial GraphicsAssetSystem::resolve_material(MaterialHandle<T> handle, AssetUsageContext& ctx,
                                                       AssetRequest request, bool allow_default, MaterialBatch* batch)
{
    const auto id = ErasedHandle::from(handle);

    auto result = resolve_material_impl(handle, ctx, request, allow_default, batch);

    if (!inspect(id))
        return result;

    return track_acquisition(id, ctx.consumer(), std::move(result));
}

template <typename T>
ResolvedMaterial GraphicsAssetSystem::resolve_material_impl(MaterialHandle<T> handle, AssetUsageContext& ctx,
                                                            AssetRequest request, bool allow_default,
                                                            MaterialBatch* batch)
{
    auto resolve_child = [&](auto child) -> ResolvedMaterial
    {
        if (batch)
            return batch->resolve(child, false);

        return resolve_material(child, ctx, request, false);
    };

    ResolvedMaterial result;
    result.id = ErasedHandle::from(handle);
    auto* record = material_pool<T>().get(handle);
    if (!record)
    {
        auto it = m_default_materials.find(typeid(MaterialHandle<T>));
        if (allow_default && it != m_default_materials.end() && it->second != result.id)
        {
            auto fallback = resolve_child(MaterialHandle<T>{it->second.index, it->second.generation});
            if (fallback.usable())
                fallback.availability = AssetAvailability::Fallback;
            return fallback;
        }
        result.availability = AssetAvailability::Invalid;
        return result;
    }
    result.revision = record->info.revision;
    result.parameters = record->value;
    record->gpu_epoch = m_epoch;
    record->last_gpu = AssetClock::now();
    for (const auto& slot : MaterialTraits<T>::texture_slots(record->value))
    {
        ResolvedTexture texture;
        texture.requested = slot.texture;
        if (slot.texture.is_valid())
        {
            const auto* meta = metadata(slot.texture);
            if (meta && slot.view.value_or(full_texture_view(*meta)).type == slot.expected_type)
            {
                auto acquisition = acquire(slot.texture, ctx, request, slot.view);
                texture.view = acquisition.view;
                texture.availability = acquisition.availability;
            }
            else
                texture.availability = AssetAvailability::Invalid;
        }

        if (!texture.view && (!slot.texture.is_valid() || (request.allow_fallback && !slot.required_when_assigned)))
        {
            const auto fallback = fallback_texture(slot.fallback);
            AssetAcquisition<GpuTextureView> substitute;
            if (const auto* meta = metadata(fallback);
                meta && slot.view.value_or(full_texture_view(*meta)).type == slot.expected_type)
                substitute = acquire(fallback, ctx, {AssetPriority::Critical, false}, slot.view);
            texture.view = substitute.view;
            texture.availability = substitute ? AssetAvailability::Fallback : substitute.availability;
        }

        if (!texture.view)
        {
            result.availability =
                texture.availability == AssetAvailability::Failed || texture.availability == AssetAvailability::Invalid
                    ? AssetAvailability::Failed
                    : AssetAvailability::Pending;
        }
        else if (slot.texture.is_valid() && texture.availability == AssetAvailability::Fallback && result.usable())
            result.availability = AssetAvailability::Degraded;

        result.textures.push_back(texture);
    }

    MaterialTraits<T>::visit_materials(record->value,
                                       [&](auto child)
                                       {
                                           auto resolved = resolve_child(child);
                                           if (!resolved.usable())
                                               result.availability = resolved.availability;
                                           else if (resolved.availability != AssetAvailability::Ready &&
                                                    result.usable())
                                               result.availability = AssetAvailability::Degraded;

                                           result.dependencies.push_back(std::move(resolved));
                                       });

    return result;
}

template <typename TRecord, typename TPayload> void GraphicsAssetSystem::install_cpu(TRecord& r, TPayload&& payload)
{
    auto ptr = std::make_shared<const typename TRecord::Payload>(std::forward<TPayload>(payload));
    m_cpu_allocations.push_back({ptr, r.metadata.payload_bytes});
    r.cpu = std::move(ptr);
    r.info.cpu_bytes = r.metadata.payload_bytes;
    r.info.cpu_resident = true;
    r.info.cpu_job = AssetJobState::Idle;
}

template <typename TRecord> void GraphicsAssetSystem::demand_cpu(TRecord& r, AssetRequest request)
{
    auto now = AssetClock::now();
    if (r.cpu_epoch != m_epoch)
    {
        if (r.cpu_epoch + 1 != m_epoch)
            r.first_cpu = now;
        r.cpu_priority = request.priority;
    }
    else
        r.cpu_priority = std::max(r.cpu_priority, request.priority);

    r.cpu_epoch = m_epoch;
    r.last_cpu = now;

    if (!r.cpu && r.info.cpu_job == AssetJobState::Idle)
        r.info.cpu_job = AssetJobState::Queued;
}

template <typename TRecord> void GraphicsAssetSystem::demand_gpu(TRecord& r, AssetRequest request)
{
    auto now = AssetClock::now();
    if (r.gpu_epoch != m_epoch)
    {
        if (r.gpu_epoch + 1 != m_epoch)
            r.first_gpu = now;
        r.gpu_priority = request.priority;
    }
    else
        r.gpu_priority = std::max(r.gpu_priority, request.priority);

    r.gpu_epoch = m_epoch;
    r.last_gpu = now;

    if (!r.gpu)
    {
        if (r.info.gpu_job == AssetJobState::Idle)
        {
            r.info.gpu_job = AssetJobState::Queued;
        }

        if (!r.cpu && !r.source.supports_ranges() && r.info.gpu_job != AssetJobState::Failed)
        {
            demand_cpu(r, request);
        }
    }
}
template <typename TRecord>
auto GraphicsAssetSystem::acquire_cpu_record(TRecord* r, AssetRequest req)
    -> AssetCpuAcquisition<typename TRecord::Payload>
{
    if (!r)
        return {};

    demand_cpu(*r, req);

    if (r->cpu)
        return {AssetAvailability::Ready, r->cpu};

    return {r->info.cpu_job == AssetJobState::Failed ? AssetAvailability::Failed : AssetAvailability::Pending, {}};
}

template <typename TRecord> bool GraphicsAssetSystem::start_load(TRecord& r)
{
    using PayloadType = typename TRecord::Payload;
    if (!r.source)
    {
        r.info.cpu_job = AssetJobState::Failed;
        r.info.error = "Asset has no reload source";
        return false;
    }

    auto source = r.source;
    const auto id = r.info.id;
    const auto revision = r.info.revision;
    auto task = std::make_shared<std::packaged_task<PayloadType()>>([source = std::move(source)] { return source(); });
    auto future = std::make_shared<std::future<PayloadType>>(task->get_future());
    CpuJob job;
    job.reserved = r.metadata.payload_bytes;
    job.collect = [this, future, id, revision]() mutable
    {
        if (future->wait_for(std::chrono::seconds(0)) != std::future_status::ready)
            return false;

        auto* base = find(id);
        auto* record = base && base->info.revision == revision ? static_cast<TRecord*>(base) : nullptr;
        try
        {
            PayloadType payload = future->get();
            if (record)
            {
                auto metadata = [&]
                {
                    if constexpr (std::is_same_v<PayloadType, MeshAsset>)
                        return describe_mesh(payload);
                    else
                        return describe_texture(payload);
                }();

                if (!same_metadata(record->metadata, metadata))
                    throw std::runtime_error("Reload source metadata changed");

                // Sources are immutable for this revision. A source change must
                // be committed through replace(), not silently published here
                if (metadata.payload_bytes > m_budget.cpu_bytes ||
                    committed_cpu_bytes() > m_budget.cpu_bytes - metadata.payload_bytes)
                {
                    record->info.cpu_job = AssetJobState::Queued;
                    return true;
                }

                install_cpu(*record, std::move(payload));
                record->info.error.clear();
            }
        }
        catch (const std::exception& e)
        {
            if (record)
            {
                record->info.cpu_job = AssetJobState::Failed;
                record->info.error = e.what();
            }
        }
        catch (...)
        {
            if (record)
            {
                record->info.cpu_job = AssetJobState::Failed;
                record->info.error = "Unknown CPU loading failure";
            }
        }
        return true;
    };

    m_cpu_jobs.push_back(std::move(job));

    try
    {
        m_cpu_workers.enqueue([task] { (*task)(); });
    }
    catch (...)
    {
        m_cpu_jobs.pop_back();

        throw;
    }

    r.info.cpu_job = AssetJobState::Loading;

    return true;
}

template <typename TRecord> void GraphicsAssetSystem::publish_upload(TRecord& r)
{
    if (!r.uploading || !r.uploading->cursor.finished || !r.upload_token.complete())
    {
        return;
    }

    r.gpu = std::move(r.uploading->destination);
    clear_stream_reads(r);
    r.uploading.reset();
    r.upload_token = {};
    r.info.gpu_job = AssetJobState::Idle;
    r.info.gpu_resident = true;
    r.info.gpu_bytes = r.gpu->bytes;
    r.info.representation_version = r.gpu->version;
    if (r.info.cpu_job != AssetJobState::Failed)
        r.info.error.clear();
}

template <typename TRecord, typename THandle, typename TPayload>
bool GraphicsAssetSystem::replace_stream(THandle handle, asset_detail::Pool<THandle, TRecord>& pool, TPayload payload,
                                         AssetSource<TPayload> source)
{
    auto* r = pool.get(handle);
    if (!r)
        return false;

    auto meta = [&]
    {
        if constexpr (std::is_same_v<TPayload, MeshAsset>)
            return describe_mesh(payload);
        else
            return describe_texture(payload);
    }();

    // Replacing a payload is explicit; existing recording contexts own their
    // old physical representations. Old async work is invalidated by revision
    auto ptr = std::make_shared<const TPayload>(std::move(payload));
    validate_asset_source(meta, source);
    m_cpu_allocations.push_back({ptr, meta.payload_bytes});
    r->metadata = std::move(meta);
    r->source = std::move(source);
    r->cpu = std::move(ptr);
    r->gpu.reset();

    abort_upload(*r);
    ++r->info.revision;
    r->info.cpu_resident = true;
    r->info.gpu_resident = false;
    r->info.reloadable = bool(r->source);
    r->info.cpu_bytes = r->metadata.payload_bytes;
    r->info.gpu_bytes = 0;
    r->info.cpu_job = r->info.gpu_job = AssetJobState::Idle;
    r->info.error.clear();
    return true;
}

template <typename TRecord> void GraphicsAssetSystem::ensure_upload(TRecord& r)
{
    if (r.uploading)
        return;

    const uint64_t used = committed_gpu_bytes();

    const uint64_t budget = used < m_budget.gpu_bytes ? m_budget.gpu_bytes - used : 0;

    if constexpr (std::is_same_v<typename TRecord::Payload, MeshAsset>)
    {
        r.uploading.emplace(m_mesh_backend.begin_upload(r.metadata, m_next_version++, budget));
    }
    else
    {
        r.uploading.emplace(m_texture_backend.begin_upload(r.metadata, m_next_version++, budget));
    }
}

template <typename TRecord>
asset_detail::UploadChunk GraphicsAssetSystem::plan_upload(const TRecord& r, asset_detail::UploadCursor cursor,
                                                           uint64_t limit)
{
    if constexpr (std::is_same_v<typename TRecord::Payload, MeshAsset>)
    {
        return asset_detail::MeshBackend::plan_chunk(r.metadata, cursor, limit);
    }
    else
    {
        return asset_detail::TextureBackend::plan_chunk(r.metadata, cursor, limit);
    }
}

template <typename TRecord>
void GraphicsAssetSystem::record_upload(TRecord& r, const asset_detail::UploadChunk& chunk,
                                        std::span<const std::byte> bytes, GpuUploadManager::Batch& batch)
{
    ensure_upload(r);

    if constexpr (std::is_same_v<typename TRecord::Payload, MeshAsset>)
    {
        m_mesh_backend.record_chunk(*r.uploading, chunk, bytes, batch);
    }
    else
    {
        m_texture_backend.record_chunk(r.metadata, *r.uploading, chunk, bytes, batch);
    }
}

template <typename TRecord> void GraphicsAssetSystem::clear_stream_reads(TRecord& r)
{
    for (const auto& chunk : r.reads)
    {
        chunk->cancelled.store(true, std::memory_order_relaxed);
    }

    r.reads.clear();
}

template <typename TRecord> void GraphicsAssetSystem::abort_upload(TRecord& r)
{
    clear_stream_reads(r);

    r.uploading.reset();

    r.upload_token = {};
}

template <typename TRecord> bool GraphicsAssetSystem::queue_stream_read(TRecord& r)
{
    using namespace asset_detail;

    if (r.cpu || r.gpu || !r.source.supports_ranges())
    {
        return false;
    }

    const uint64_t used = m_streaming_reserved->load(std::memory_order_relaxed);
    const uint64_t available = used < m_budget.cpu_streaming_bytes ? m_budget.cpu_streaming_bytes - used : 0;
    const uint64_t limit =
        std::min({available, m_budget.upload_chunk_bytes, m_budget.upload_bytes_per_update, m_uploads.page_size()});
    if (!limit)
        return false;

    UploadCursor cursor;

    // Read ahead beyond already queued chunks
    if (!r.reads.empty())
    {
        cursor = r.reads.back()->plan.next;
    }
    else if (r.uploading)
    {
        cursor = r.uploading->cursor;
    }

    if (cursor.finished)
        return false;

    const auto plan = plan_upload(r, cursor, limit);
    if (!plan)
        return false;

    ensure_upload(r);

    auto source = r.source.ranges();
    auto chunk = std::make_shared<StreamReadChunk>(plan, m_streaming_reserved);

    r.reads.push_back(chunk);

    try
    {
        m_cpu_workers.enqueue(
            [source = std::move(source), chunk]
            {
                try
                {
                    if (!chunk->cancelled.load(std::memory_order_relaxed))
                    {
                        chunk->data.resize(static_cast<size_t>(chunk->plan.source_bytes));

                        source->read(chunk->plan.source_region, chunk->plan.source_offset, chunk->data);
                    }
                }
                catch (...)
                {
                    chunk->error = std::current_exception();
                }

                chunk->completed.store(true, std::memory_order_release);
            });
    }
    catch (...)
    {
        r.reads.pop_back();

        throw;
    }

    return true;
}

} // namespace omega

#endif // OMEGA_GRAPHICS_ASSET_SYSTEM_TPP
