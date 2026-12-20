#include <omega_graphics/assets/graphics_asset_system.hpp>

#include <algorithm>
#include <cstring>
#include <numeric>
#include <tuple>

namespace omega
{

namespace
{

uint64_t available(uint64_t budget, uint64_t used)
{
    return used >= budget ? 0 : budget - used;
}

// Every 2 seconds of continuous waiting raises effective scheduling priority
int score(AssetPriority priority, AssetClock::time_point start)
{
    const auto age = std::chrono::duration_cast<std::chrono::seconds>(AssetClock::now() - start).count();
    return std::min<int64_t>(1000000, int(priority) * 4 + std::max<int64_t>(0, age / 2));
}

} // namespace

GraphicsAssetSystem::GraphicsAssetSystem(const ogfx::PhysicalDevice& physical, ogfx::Device& device,
                                         GpuSubmissionTracker& tracker, AssetBudget budget)
    : m_tracker(tracker),
      m_budget(budget),
      m_uploads(physical, device, tracker),
      m_mesh_backend(physical, device),
      m_texture_backend(physical, device)
{
}

GraphicsAssetSystem::~GraphicsAssetSystem()
{
    for_each_stream([](auto& r) { clear_stream_reads(r); });

    m_cpu_workers.shutdown();

    m_cpu_jobs.clear();

    drain();
}

MeshHandle GraphicsAssetSystem::create(MeshAsset payload, AssetOptions options, AssetSource<MeshAsset> source)
{
    auto r = std::make_unique<MeshRecord>();
    r->metadata = describe_mesh(payload);
    r->info.options = std::move(options);
    r->info.reloadable = bool(source);
    validate_asset_source(r->metadata, source);
    r->source = std::move(source);
    install_cpu(*r, std::move(payload));
    return m_meshes.insert(std::move(r));
}

TextureHandle GraphicsAssetSystem::create(TextureAsset payload, AssetOptions options, AssetSource<TextureAsset> source)
{
    auto r = std::make_unique<TextureRecord>();
    r->metadata = describe_texture(payload);
    r->info.options = std::move(options);
    r->info.reloadable = bool(source);
    validate_asset_source(r->metadata, source);
    r->source = std::move(source);
    install_cpu(*r, std::move(payload));
    return m_textures.insert(std::move(r));
}

MeshHandle GraphicsAssetSystem::create(MeshMetadata metadata, AssetSource<MeshAsset> source, AssetOptions options)
{
    if (!source || !metadata.payload_bytes || !metadata.vertex_count || metadata.vertex_input.bindings.empty())
        throw std::invalid_argument("Missing mesh metadata or source");

    auto r = std::make_unique<MeshRecord>();
    r->metadata = std::move(metadata);
    validate_asset_source(r->metadata, source);
    r->source = std::move(source);
    r->info.options = std::move(options);
    r->info.reloadable = true;
    return m_meshes.insert(std::move(r));
}

TextureHandle GraphicsAssetSystem::create(TextureMetadata metadata, AssetSource<TextureAsset> source,
                                          AssetOptions options)
{
    if (!source || !metadata.payload_bytes || !metadata.width || !metadata.height || !metadata.depth ||
        !metadata.array_layers || !metadata.mip_levels)
        throw std::invalid_argument("Missing texture metadata or source");

    auto r = std::make_unique<TextureRecord>();
    r->metadata = std::move(metadata);
    validate_asset_source(r->metadata, source);
    r->source = std::move(source);
    r->info.options = std::move(options);
    r->info.reloadable = true;
    return m_textures.insert(std::move(r));
}

asset_detail::IPool* GraphicsAssetSystem::find_pool(std::type_index type)
{
    return const_cast<asset_detail::IPool*>(std::as_const(*this).find_pool(type));
}

const asset_detail::IPool* GraphicsAssetSystem::find_pool(std::type_index type) const
{
    if (type == typeid(MeshHandle))
        return &m_meshes;

    if (type == typeid(TextureHandle))
        return &m_textures;

    auto it = m_materials.find(type);
    return it == m_materials.end() ? nullptr : it->second.get();
}

auto GraphicsAssetSystem::find(ErasedHandle id) -> Record*
{
    auto* pool = find_pool(id.type);
    return pool ? pool->find(id) : nullptr;
}

auto GraphicsAssetSystem::find(ErasedHandle id) const -> const Record*
{
    auto* pool = find_pool(id.type);
    return pool ? pool->find(id) : nullptr;
}

const AssetInfo* GraphicsAssetSystem::inspect(ErasedHandle id) const
{
    auto* r = find(id);
    return r ? &r->info : nullptr;
}

uint64_t GraphicsAssetSystem::dependency_revision(ErasedHandle id) const
{
    const auto* record = find(id);
    if (!record)
        return 0;

    uint64_t hash = record->info.revision;
    for (auto dep : record->dependencies)
    {
        const uint64_t value = dependency_revision(dep);
        hash ^= value + ErasedHandleHash{}(dep) + 0x9e3779b97f4a7c15ull + (hash << 6) + (hash >> 2);
    }

    return hash;
}

const MeshMetadata* GraphicsAssetSystem::metadata(MeshHandle h) const
{
    auto* r = m_meshes.get(h);
    return r ? &r->metadata : nullptr;
}

const TextureMetadata* GraphicsAssetSystem::metadata(TextureHandle h) const
{
    auto* r = m_textures.get(h);
    return r ? &r->metadata : nullptr;
}

MeshAsset GraphicsAssetSystem::snapshot(MeshHandle handle) const
{
    const auto* record = m_meshes.get(handle);
    if (!record)
        throw std::invalid_argument("Invalid mesh handle");

    if (record->cpu)
        return *record->cpu;
    if (record->source)
        return record->source();

    throw std::runtime_error("Mesh has no CPU payload or reloadable source");
}

TextureAsset GraphicsAssetSystem::snapshot(TextureHandle handle) const
{
    const auto* record = m_textures.get(handle);
    if (!record)
        throw std::invalid_argument("Invalid texture handle");

    if (record->cpu)
        return *record->cpu;
    if (record->source)
        return record->source();

    throw std::runtime_error("Texture has no CPU payload or reloadable source");
}

bool GraphicsAssetSystem::retain(ErasedHandle id, AssetReferenceKind kind)
{
    auto* r = find(id);

    if (!r)
        return false;

    const auto index = static_cast<size_t>(kind);
    if (index >= r->info.references_by_kind.size())
        return false;

    if (r->info.references == std::numeric_limits<uint32_t>::max())
    {
        return false;
    }

    ++r->info.references;
    ++r->info.references_by_kind[index];

    return true;
}

bool GraphicsAssetSystem::release(ErasedHandle id, AssetReferenceKind kind)
{
    auto* r = find(id);

    if (!r)
        return false;

    const auto index = static_cast<size_t>(kind);
    if (index >= r->info.references_by_kind.size())
        return false;

    auto& count = r->info.references_by_kind[index];
    if (!count)
        return false;

    --count;
    --r->info.references;

    return true;
}

void GraphicsAssetSystem::set_listed(ErasedHandle id, bool listed)
{
    if (auto* record = find(id))
        record->info.listed = listed;
}

bool GraphicsAssetSystem::destroy(ErasedHandle id)
{
    auto* r = find(id);
    if (!r || r->info.references || r->info.options.policy == ResidencyPolicy::Pinned)
        return false;

    if (id.type == typeid(MeshHandle))
    {
        clear_stream_reads(*static_cast<MeshRecord*>(r));
    }
    else if (id.type == typeid(TextureHandle))
    {
        clear_stream_reads(*static_cast<TextureRecord*>(r));
    }

    auto deps = r->dependencies;

    if (!find_pool(id.type)->erase(id))
        return false;

    for (auto dep : deps)
        release(dep, AssetReferenceKind::Dependency);

    return true;
}

bool GraphicsAssetSystem::set_policy(ErasedHandle id, ResidencyPolicy policy)
{
    auto* r = find(id);
    if (!r)
        return false;

    for (const auto& [_, h] : m_fallbacks)
    {
        if (ErasedHandle::from(h) == id && policy != ResidencyPolicy::Pinned)
            return false;
    }

    r->info.options.policy = policy;
    return true;
}

bool GraphicsAssetSystem::rename(ErasedHandle id, std::string name)
{
    auto* record = find(id);
    if (!record || name.empty())
        return false;
    record->info.options.name = std::move(name);
    return true;
}

bool GraphicsAssetSystem::retry(ErasedHandle id)
{
    auto* r = find(id);
    if (!r)
        return false;
    if (r->info.cpu_job == AssetJobState::Failed)
        r->info.cpu_job = AssetJobState::Idle;

    if (r->info.gpu_job == AssetJobState::Failed)
        r->info.gpu_job = AssetJobState::Idle;

    r->info.error.clear();
    return true;
}

bool GraphicsAssetSystem::depends_on(ErasedHandle from, ErasedHandle target,
                                     std::unordered_set<ErasedHandle, ErasedHandleHash>& visited) const
{
    if (from == target)
        return true;

    if (!visited.insert(from).second)
        return false;

    auto* r = find(from);
    if (!r)
        return false;

    for (auto dep : r->dependencies)
    {
        if (depends_on(dep, target, visited))
            return true;
    }

    return false;
}

bool GraphicsAssetSystem::change_dependencies(Record& r, std::vector<ErasedHandle> deps)
{
    // One edge per distinct resource per owner, regardless of slot count
    std::unordered_set<ErasedHandle, ErasedHandleHash> unique;
    std::erase_if(deps, [&](ErasedHandle id) { return !unique.insert(id).second; });
    for (auto id : deps)
    {
        std::unordered_set<ErasedHandle, ErasedHandleHash> visited;
        auto* child = find(id);
        if (!child || depends_on(id, r.info.id, visited))
            return false;
        if (std::find(r.dependencies.begin(), r.dependencies.end(), id) == r.dependencies.end() &&
            child->info.references == std::numeric_limits<uint32_t>::max())
            return false;
    }

    for (auto id : deps)
    {
        if (std::find(r.dependencies.begin(), r.dependencies.end(), id) == r.dependencies.end())
            retain(id, AssetReferenceKind::Dependency);
    }

    for (auto id : r.dependencies)
    {
        if (!unique.contains(id))
            release(id, AssetReferenceKind::Dependency);
    }

    r.dependencies = std::move(deps);
    return true;
}

bool GraphicsAssetSystem::replace(MeshHandle h, MeshAsset p, AssetSource<MeshAsset> s)
{
    return replace_stream(h, m_meshes, std::move(p), std::move(s));
}

bool GraphicsAssetSystem::replace(TextureHandle h, TextureAsset p, AssetSource<TextureAsset> s)
{
    return replace_stream(h, m_textures, std::move(p), std::move(s));
}

AssetAcquisition<GpuMeshDrawData> GraphicsAssetSystem::acquire(MeshHandle h, AssetUsageContext& ctx, AssetRequest req)
{
    auto* r = m_meshes.get(h);

    if (!r)
        return {};

    using Result = AssetAcquisition<GpuMeshDrawData>;

    demand_gpu(*r, req);

    if (!r->gpu)
    {
        return track_acquisition(r->info.id, ctx.consumer(), Result{availability(*r), nullptr});
    }

    ctx.protect(r->gpu);

    return track_acquisition(r->info.id, ctx.consumer(), Result{AssetAvailability::Ready, &r->gpu->draw});
}
AssetAcquisition<GpuTextureView> GraphicsAssetSystem::acquire(TextureHandle h, AssetUsageContext& ctx, AssetRequest req,
                                                              std::optional<TextureViewDesc> desc)
{
    auto* r = m_textures.get(h);

    if (!r)
        return {};

    using Result = AssetAcquisition<GpuTextureView>;

    const auto complete = [&](Result result)
    {
        return track_acquisition(r->info.id, ctx.consumer(), result);
    };

    demand_gpu(*r, req);

    if (!r->gpu)
        return complete({availability(*r), nullptr});

    const GpuTextureView* view = nullptr;

    try
    {
        view = r->gpu->get_view(r->metadata, desc.value_or(full_texture_view(r->metadata)));
    }
    catch (const std::exception& e)
    {
        r->info.error = e.what();

        return complete({AssetAvailability::Failed, nullptr});
    }

    if (!view)
        return complete({AssetAvailability::Invalid, nullptr});

    ctx.protect(r->gpu);

    return complete({AssetAvailability::Ready, view});
}
AssetCpuAcquisition<MeshAsset> GraphicsAssetSystem::acquire_cpu(MeshHandle h, AssetRequest req, AssetConsumer consumer)
{
    auto* record = m_meshes.get(h);
    if (!record)
        return {};

    return track_acquisition(record->info.id, consumer, acquire_cpu_record(record, req), true);
}

AssetCpuAcquisition<TextureAsset> GraphicsAssetSystem::acquire_cpu(TextureHandle h, AssetRequest req,
                                                                   AssetConsumer consumer)
{
    auto* record = m_textures.get(h);
    if (!record)
        return {};

    return track_acquisition(record->info.id, consumer, acquire_cpu_record(record, req), true);
}

void GraphicsAssetSystem::request(MeshHandle h, AssetRequest req)
{
    if (auto* r = m_meshes.get(h))
        demand_gpu(*r, req);
}

void GraphicsAssetSystem::request(TextureHandle h, AssetRequest req)
{
    if (auto* r = m_textures.get(h))
        demand_gpu(*r, req);
}

AssetConsumerUsage GraphicsAssetSystem::consumer_usage(ErasedHandle id, AssetConsumer consumer) const
{
    if (!find(id))
        return {};

    const auto asset_it = m_previous_usage.find(id);
    if (asset_it == m_previous_usage.end())
        return {};

    const auto consumer_it = asset_it->second.find(consumer);
    if (consumer_it == asset_it->second.end())
        return {};

    return consumer_it->second;
}

std::optional<AssetStreamingInfo> GraphicsAssetSystem::streaming_info(ErasedHandle id) const
{
    const auto* r = find(id);
    if (!r)
        return std::nullopt;

    if (id.type == typeid(MeshHandle))
    {
        return describe_streaming(*static_cast<const MeshRecord*>(r));
    }

    if (id.type == typeid(TextureHandle))
    {
        return describe_streaming(*static_cast<const TextureRecord*>(r));
    }

    return std::nullopt;
}

TextureHandle GraphicsAssetSystem::fallback_texture(MaterialTextureFallback desc)
{
    if (desc.texture.is_valid())
        return desc.texture;

    const auto& c = desc.rgba;
    const uint32_t key = uint32_t(c[0]) | uint32_t(c[1]) << 8 | uint32_t(c[2]) << 16 | uint32_t(c[3]) << 24;
    if (auto it = m_fallbacks.find(key); it != m_fallbacks.end())
        return it->second;

    TextureAsset asset;
    asset.width = asset.height = 1;
    asset.format = ogfx::Format::RGBA8_UNORM;
    TextureSubresource sub;
    for (auto channel : c)
        sub.data.push_back(static_cast<std::byte>(channel));

    asset.subresources.push_back(std::move(sub));
    auto handle = create(std::move(asset), {"Material fallback", ResidencyPolicy::Pinned});
    m_fallbacks.emplace(key, handle);
    return handle;
}
uint64_t GraphicsAssetSystem::committed_gpu_bytes() const
{
    return m_mesh_backend.committed_bytes() + m_texture_backend.committed_bytes();
}

uint64_t GraphicsAssetSystem::committed_cpu_bytes() const
{
    uint64_t bytes = 0;
    for (const auto& a : m_cpu_allocations)
    {
        if (!a.payload.expired())
            bytes += a.bytes;
    }

    return bytes;
}
uint64_t GraphicsAssetSystem::reserved_cpu_bytes() const
{
    uint64_t bytes = 0;
    for (const auto& job : m_cpu_jobs)
        bytes += job.reserved;

    return bytes;
}

AssetMemoryStats GraphicsAssetSystem::memory_stats() const
{
    return {committed_cpu_bytes(),
            reserved_cpu_bytes(),
            m_mesh_backend.committed_bytes(),
            m_texture_backend.committed_bytes(),
            m_uploads.committed_bytes(),
            m_streaming_reserved->load(std::memory_order_relaxed)};
}

void GraphicsAssetSystem::begin_frame()
{
    m_previous_usage.swap(m_current_usage);
    m_current_usage.clear();

    ++m_epoch;
    m_tracker.poll();
    for_each_stream([this](auto& r) { publish_upload(r); });
    std::erase_if(m_cpu_jobs, [](auto& job) { return job.collect(); });
    std::erase_if(m_cpu_allocations, [](const auto& a) { return a.payload.expired(); });
    m_texture_backend.trim();
    m_mesh_backend.trim();
}

void GraphicsAssetSystem::schedule_cpu()
{
    struct Candidate
    {
        Record* r;

        int priority;

        uint64_t bytes;

        std::function<bool()> start;
    };

    std::vector<Candidate> candidates;

    for_each_stream(
        [&](auto& r)
        {
            if (r.cpu_epoch != m_epoch || r.cpu || r.info.cpu_job != AssetJobState::Queued)
            {
                return;
            }

            candidates.push_back({&r,

                                  score(r.cpu_priority, r.first_cpu),

                                  r.metadata.payload_bytes,

                                  [this, &r]
                                  {
                                      return start_load(r);
                                  }});
        });

    std::stable_sort(candidates.begin(), candidates.end(),
                     [](const auto& a, const auto& b) { return a.priority > b.priority; });

    uint64_t remaining = available(available(m_budget.cpu_bytes, committed_cpu_bytes()), reserved_cpu_bytes());

    for (auto& candidate : candidates)
    {
        if (candidate.bytes > m_budget.cpu_bytes)
        {
            candidate.r->info.cpu_job = AssetJobState::Failed;
            candidate.r->info.error = "CPU payload exceeds asset budget";
            continue;
        }

        if (candidate.bytes > remaining)
        {
            m_cpu_admission_bytes = std::max(m_cpu_admission_bytes, candidate.bytes);
            m_pressure_cpu = true;
            continue;
        }

        try
        {
            if (candidate.start())
                remaining -= candidate.bytes;
        }
        catch (const std::exception& e)
        {
            candidate.r->info.cpu_job = AssetJobState::Failed;
            candidate.r->info.error = e.what();
        }
    }
}

void GraphicsAssetSystem::schedule_gpu()
{
    using namespace asset_detail;

    struct Candidate
    {
        Record* record = nullptr;

        int priority = 0;

        uint64_t allocation_bytes = 0;

        UploadCursor cursor;

        size_t consumed_reads = 0;

        bool streamed = false;

        bool pending = false;
        bool blocked = false;

        std::function<UploadChunk(UploadCursor, size_t, uint64_t)> next;
        std::function<void(const UploadChunk&, size_t, GpuUploadManager::Batch&)> stage;
        std::function<void(UploadCursor, size_t, const GpuSubmissionTracker::Token&)> submitted;
        std::function<void()> abort;
    };

    std::vector<Candidate> candidates;

    for_each_stream(
        [&](auto& r)
        {
            if (r.gpu_epoch != m_epoch || r.gpu)
                return;

            if (r.info.gpu_job != AssetJobState::Queued && r.info.gpu_job != AssetJobState::Uploading)
            {
                return;
            }

            if (r.uploading && r.uploading->cursor.finished)
            {
                return;
            }

            if (!r.cpu && r.reads.empty())
                return;

            using R = std::remove_reference_t<decltype(r)>;

            Candidate candidate;
            candidate.record = &r;
            candidate.priority = score(r.gpu_priority, r.first_gpu);
            candidate.streamed = !r.cpu;

            if (r.uploading)
                candidate.cursor = r.uploading->cursor;

            if constexpr (std::is_same_v<typename R::Payload, MeshAsset>)
            {
                candidate.allocation_bytes = r.metadata.payload_bytes;
            }
            else
            {
                candidate.allocation_bytes = r.metadata.estimated_gpu_bytes;
            }

            candidate.next = [this, &r](UploadCursor cursor, size_t consumed, uint64_t limit) -> UploadChunk
            {
                // Complete CPU payload available
                if (r.cpu)
                    return plan_upload(r, cursor, limit);

                // Range-readable source
                if (consumed >= r.reads.size())
                    return {};

                const auto& read = r.reads[consumed];

                if (!read->ready())
                    return {};

                if (read->error)
                {
                    try
                    {
                        std::rethrow_exception(read->error);
                    }
                    catch (const std::exception&)
                    {
                        throw;
                    }
                    catch (...)
                    {
                        throw std::runtime_error("Unknown streaming read failure");
                    }
                }

                if (!(read->plan.begin == cursor))
                {
                    throw std::logic_error("Unexpected streaming cursor");
                }

                if (read->plan.transfer_bytes > limit)
                    return {};

                return read->plan;
            };

            candidate.stage = [this, &r](const UploadChunk& chunk, size_t consumed, GpuUploadManager::Batch& batch)
            {
                std::span<const std::byte> bytes;

                if (r.cpu)
                {
                    const auto region = payload_region(*r.cpu, chunk.source_region);

                    if (chunk.source_offset > region.size() || chunk.source_bytes > region.size() - chunk.source_offset)
                    {
                        throw std::logic_error("Invalid resident payload range");
                    }

                    bytes = region.subspan(static_cast<size_t>(chunk.source_offset),

                                           static_cast<size_t>(chunk.source_bytes));
                }
                else
                {
                    bytes = r.reads.at(consumed)->data;
                }

                record_upload(r, chunk, bytes, batch);
            };

            candidate.submitted = [&r](UploadCursor cursor, size_t consumed, const GpuSubmissionTracker::Token& token)
            {
                r.uploading->cursor = cursor;
                r.upload_token = token;
                r.info.gpu_job = AssetJobState::Uploading;

                // Staging already owns a copy of the bytes
                // Temporary CPU data can go
                while (consumed--)
                    r.reads.pop_front();

                if (r.info.cpu_job != AssetJobState::Failed)
                    r.info.error.clear();
            };

            candidate.abort = [&r]
            {
                abort_upload(r);
            };

            candidates.push_back(std::move(candidate));
        });

    std::stable_sort(candidates.begin(), candidates.end(),

                     [](const auto& a, const auto& b) { return a.priority > b.priority; });

    uint64_t remaining = m_budget.upload_bytes_per_update;
    const uint64_t capacity = std::min(m_budget.upload_chunk_bytes, m_uploads.page_size());
    if (!remaining || !capacity)
        return;

    std::vector<Candidate*> staged;
    staged.reserve(candidates.size());

    bool batch_open = false;

    const auto flush = [&]()
    {
        if (!batch_open)
            return;

        if (staged.empty())
        {
            m_uploads.cancel();
        }
        else
        {
            const auto token = m_uploads.submit();

            for (auto* candidate : staged)
            {
                candidate->submitted(candidate->cursor, candidate->consumed_reads, token);
                candidate->consumed_reads = 0;
                candidate->pending = false;
            }
        }

        staged.clear();

        batch_open = false;
    };

    try
    {
        bool stop = false;

        while (remaining && !stop)
        {
            bool progressed = false;

            for (auto& candidate : candidates)
            {
                if (!remaining || stop)
                    break;

                if (candidate.blocked || candidate.cursor.finished)
                {
                    continue;
                }

                const uint64_t limit = std::min(remaining, capacity);

                try
                {
                    const auto chunk = candidate.next(candidate.cursor, candidate.consumed_reads, limit);

                    if (!chunk)
                        continue;

                    auto* item = batch_open ? m_uploads.begin_item() : m_uploads.begin();

                    if (!item)
                    {
                        stop = true;

                        break;
                    }

                    batch_open = true;

                    candidate.stage(chunk, candidate.consumed_reads, *item);

                    m_uploads.commit_item();

                    candidate.cursor = chunk.next;

                    if (candidate.streamed)
                        ++candidate.consumed_reads;

                    if (!candidate.pending)
                    {
                        staged.push_back(&candidate);

                        candidate.pending = true;
                    }

                    remaining -= chunk.transfer_bytes;

                    progressed = true;
                }
                catch (const StagingBudgetDeferred&)
                {
                    m_uploads.discard_item();

                    const bool had_work = !staged.empty();

                    flush();

                    if (!had_work)
                        stop = true;
                    else
                        progressed = true;
                }
                catch (const BudgetDeferred& e)
                {
                    m_uploads.discard_item();

                    candidate.blocked = true;
                    candidate.record->info.error = e.what();

                    m_gpu_admission_bytes = std::max(m_gpu_admission_bytes, candidate.allocation_bytes);

                    m_pressure_gpu = true;
                }
                catch (const std::exception& e)
                {
                    m_uploads.discard_item();

                    flush();

                    candidate.abort();
                    candidate.blocked = true;
                    candidate.record->info.gpu_job = AssetJobState::Failed;
                    candidate.record->info.error = e.what();

                    m_mesh_backend.trim();

                    m_texture_backend.trim();
                }
            }

            if (!progressed)
                break;
        }

        flush();
    }
    catch (...)
    {
        m_uploads.cancel();

        // Unsubmitted cursor changes and consumed-read
        // counts are local to the candidate collection
        m_mesh_backend.trim();

        m_texture_backend.trim();

        throw;
    }
}

void GraphicsAssetSystem::evict()
{
    const auto now = AssetClock::now();
    auto threshold = [](uint64_t budget, uint64_t percent)
    {
        return budget / 100 * percent;
    };
    auto cpu_used = [&]
    {
        return committed_cpu_bytes() + reserved_cpu_bytes();
    };
    auto gpu_used = [&]
    {
        return committed_gpu_bytes();
    };
    if (cpu_used() >= threshold(m_budget.cpu_bytes, 90))
        m_pressure_cpu = true;
    if (gpu_used() >= threshold(m_budget.gpu_bytes, 90))
        m_pressure_gpu = true;
    struct Candidate
    {
        int tier;
        AssetClock::time_point last;
        bool expired;
        std::function<void()> evict;
    };
    std::vector<Candidate> cpu, gpu;
    for_each_stream(
        [&](auto& r)
        {
            if (r.info.options.policy == ResidencyPolicy::Pinned)
                return;

            bool minimum = r.info.references && r.info.options.policy == ResidencyPolicy::KeepMinimum;
            const int tier = minimum ? 2 : r.info.references ? 1 : 0;
            if (r.cpu && r.source && r.cpu_epoch != m_epoch && r.cpu.use_count() == 1 &&
                (!r.uploading || r.source.supports_ranges()))
            {
                cpu.push_back({tier, r.last_cpu, now - r.last_cpu >= m_budget.cpu_idle, [&r]
                               {
                                   r.cpu.reset();
                                   r.info.cpu_resident = false;
                                   r.info.cpu_bytes = 0;
                               }});
            }

            if (r.gpu && r.gpu_epoch != m_epoch && r.gpu.use_count() == 1)
            {
                gpu.push_back({tier, r.last_gpu,
                               now - r.last_gpu >= (minimum ? m_budget.minimum_idle : m_budget.gpu_idle), [&r]
                               {
                                   r.gpu.reset();
                                   r.info.gpu_resident = false;
                                   r.info.gpu_bytes = 0;
                               }});
            }
            else if (r.uploading && !r.uploading->cursor.finished && r.gpu_epoch != m_epoch)
            {
                gpu.push_back({tier, r.last_gpu,
                               now - r.last_gpu >= (minimum ? m_budget.minimum_idle : m_budget.gpu_idle), [&r]
                               {
                                   abort_upload(r);
                                   r.info.gpu_job = AssetJobState::Idle;
                               }});
            }
        });

    auto order = [](const Candidate& a, const Candidate& b)
    {
        return std::tie(a.tier, a.last) < std::tie(b.tier, b.last);
    };
    std::sort(cpu.begin(), cpu.end(), order);
    std::sort(gpu.begin(), gpu.end(), order);
    const auto cpu_target =
        std::min(threshold(m_budget.cpu_bytes, 80), available(m_budget.cpu_bytes, m_cpu_admission_bytes));
    const auto gpu_target =
        std::min(threshold(m_budget.gpu_bytes, 80), available(m_budget.gpu_bytes, m_gpu_admission_bytes));
    for (auto& c : cpu)
    {
        if (c.expired || (m_pressure_cpu && cpu_used() > cpu_target))
            c.evict();
    }
    for (auto& c : gpu)
    {
        if (c.expired || (m_pressure_gpu && gpu_used() > gpu_target))
        {
            c.evict();
            m_mesh_backend.trim();
            m_texture_backend.trim();
        }
    }

    if (cpu_used() <= cpu_target)
    {
        m_pressure_cpu = false;
        m_cpu_admission_bytes = 0;
    }
    if (gpu_used() <= gpu_target)
    {
        m_pressure_gpu = false;
        m_gpu_admission_bytes = 0;
    }
}
void GraphicsAssetSystem::update()
{
    const uint64_t chunk_limit =
        std::min({m_budget.upload_chunk_bytes, m_budget.upload_bytes_per_update, m_uploads.page_size()});

    for_each_stream(
        [this, chunk_limit](auto& r)
        {
            if (r.info.options.policy == ResidencyPolicy::Pinned)
            {
                demand_gpu(r, {AssetPriority::Critical, false});
            }

            if (r.cpu_epoch != m_epoch && r.info.cpu_job == AssetJobState::Queued)
            {
                r.info.cpu_job = AssetJobState::Idle;
            }

            if (r.gpu_epoch != m_epoch && r.info.gpu_job == AssetJobState::Queued)
            {
                r.info.gpu_job = AssetJobState::Idle;
            }

            const bool invalid_chunk_size = std::any_of(r.reads.begin(), r.reads.end(), [chunk_limit](const auto& read)
                                                        { return read->plan.transfer_bytes > chunk_limit; });
            if (r.cpu || r.gpu_epoch != m_epoch || invalid_chunk_size)
            {
                clear_stream_reads(r);
            }
        });

    evict();

    schedule_gpu();

    schedule_stream_reads();

    schedule_cpu();
}

void GraphicsAssetSystem::drain()
{
    m_uploads.drain();
    m_tracker.drain();
}

void GraphicsAssetSystem::schedule_stream_reads()
{
    struct Candidate
    {
        int priority = 0;

        bool blocked = false;

        std::function<bool()> enqueue;
    };

    std::vector<Candidate> candidates;

    for_each_stream(
        [&](auto& r)
        {
            if (r.gpu_epoch != m_epoch || r.gpu || r.cpu || !r.source.supports_ranges())
            {
                return;
            }

            if (r.info.gpu_job != AssetJobState::Queued && r.info.gpu_job != AssetJobState::Uploading)
            {
                return;
            }

            candidates.push_back({score(r.gpu_priority, r.first_gpu), false, [this, &r]
                                  {
                                      try
                                      {
                                          return queue_stream_read(r);
                                      }
                                      catch (const asset_detail::BudgetDeferred& e)
                                      {
                                          r.info.error = e.what();

                                          uint64_t bytes = 0;

                                          using R = std::remove_reference_t<decltype(r)>;

                                          if constexpr (std::is_same_v<typename R::Payload, MeshAsset>)
                                          {
                                              bytes = r.metadata.payload_bytes;
                                          }
                                          else
                                          {
                                              bytes = r.metadata.estimated_gpu_bytes;
                                          }

                                          m_gpu_admission_bytes = std::max(m_gpu_admission_bytes, bytes);

                                          m_pressure_gpu = true;
                                      }
                                      catch (const std::exception& e)
                                      {
                                          abort_upload(r);

                                          r.info.gpu_job = AssetJobState::Failed;

                                          r.info.error = e.what();
                                      }

                                      return false;
                                  }});
        });

    std::stable_sort(candidates.begin(), candidates.end(),
                     [](const auto& a, const auto& b) { return a.priority > b.priority; });

    while (true)
    {
        bool progressed = false;

        for (auto& candidate : candidates)
        {
            if (candidate.blocked)
                continue;

            if (candidate.enqueue())
            {
                progressed = true;
            }
            else
            {
                candidate.blocked = true;
            }
        }

        if (!progressed)
            break;
    }
}

} // namespace omega
