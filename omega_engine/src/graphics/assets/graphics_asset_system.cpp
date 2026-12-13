#include <omega/graphics/assets/graphics_asset_system.hpp>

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
    : m_tracker(tracker), m_budget(budget), m_uploads(physical, device, tracker),
      m_mesh_backend(physical, device), m_texture_backend(physical, device) {}

GraphicsAssetSystem::~GraphicsAssetSystem() { drain(); m_cpu_jobs.clear(); }

MeshHandle GraphicsAssetSystem::create(MeshAsset payload, AssetOptions options, AssetSource<MeshAsset> source)
{
    auto r = std::make_unique<MeshRecord>();
    r->metadata = describe_mesh(payload);
    r->info.options = std::move(options); r->info.reloadable = bool(source); r->source = std::move(source);
    install_cpu(*r, std::move(payload));
    return m_meshes.insert(std::move(r));
}

TextureHandle GraphicsAssetSystem::create(TextureAsset payload, AssetOptions options, AssetSource<TextureAsset> source)
{
    auto r = std::make_unique<TextureRecord>();
    r->metadata = describe_texture(payload);
    r->info.options = std::move(options); r->info.reloadable = bool(source); r->source = std::move(source);
    install_cpu(*r, std::move(payload));
    return m_textures.insert(std::move(r));
}

MeshHandle GraphicsAssetSystem::create(MeshMetadata metadata, AssetSource<MeshAsset> source, AssetOptions options)
{
    if (!source || !metadata.payload_bytes || !metadata.vertex_count || metadata.vertex_input.bindings.empty())
        throw std::invalid_argument("Missing mesh metadata or source");

    auto r = std::make_unique<MeshRecord>();
    r->metadata = std::move(metadata); r->source = std::move(source);
    r->info.options = std::move(options); r->info.reloadable = true;
    return m_meshes.insert(std::move(r));
}

TextureHandle GraphicsAssetSystem::create(TextureMetadata metadata, AssetSource<TextureAsset> source, AssetOptions options)
{
    if (!source || !metadata.payload_bytes || !metadata.width || !metadata.height || !metadata.depth || !metadata.array_layers || !metadata.mip_levels)
        throw std::invalid_argument("Missing texture metadata or source");

    auto r = std::make_unique<TextureRecord>();
    r->metadata = std::move(metadata); r->source = std::move(source);
    r->info.options = std::move(options); r->info.reloadable = true;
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

auto GraphicsAssetSystem::find(AssetId id) -> Record*
{ 
    auto* pool = find_pool(id.type); 
    return pool ? pool->find(id) : nullptr; 
}

auto GraphicsAssetSystem::find(AssetId id) const -> const Record*
{ 
    auto* pool = find_pool(id.type); 
    return pool ? pool->find(id) : nullptr; 
}

const AssetInfo* GraphicsAssetSystem::inspect(AssetId id) const
{ 
    auto* r = find(id); 
    return r ? &r->info : nullptr; 
}

uint64_t GraphicsAssetSystem::dependency_revision(AssetId id) const
{
    const auto* record = find(id);
    if (!record)
        return 0;

    uint64_t hash = record->info.revision;
    for (auto dep : record->dependencies)
    {
        const uint64_t value = dependency_revision(dep);
        hash ^= value + AssetIdHash{}(dep) + 0x9e3779b97f4a7c15ull + (hash << 6) + (hash >> 2);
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

bool GraphicsAssetSystem::retain(AssetId id, AssetReferenceKind kind)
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

bool GraphicsAssetSystem::release(AssetId id, AssetReferenceKind kind)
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

bool GraphicsAssetSystem::destroy(AssetId id)
{
    auto* r = find(id);
    if (!r || r->info.references || r->info.options.policy == ResidencyPolicy::Pinned) 
        return false;

    auto deps = r->dependencies;

    if (!find_pool(id.type)->erase(id)) 
        return false;

    for (auto dep : deps)
        release(dep, AssetReferenceKind::Dependency);

    return true;
}

bool GraphicsAssetSystem::set_policy(AssetId id, ResidencyPolicy policy)
{
    auto* r = find(id);
    if (!r) 
        return false;

    for (const auto& [_, h] : m_fallbacks)
    {
        if (AssetId::from(h) == id && policy != ResidencyPolicy::Pinned)
            return false;
    }

    r->info.options.policy = policy; return true;
}

bool GraphicsAssetSystem::retry(AssetId id)
{
    auto* r = find(id); if (!r) return false;
    if (r->info.cpu_job == AssetJobState::Failed) 
        r->info.cpu_job = AssetJobState::Idle;

    if (r->info.gpu_job == AssetJobState::Failed) 
        r->info.gpu_job = AssetJobState::Idle;

    r->info.error.clear(); return true;
}

bool GraphicsAssetSystem::depends_on(AssetId from, AssetId target, std::unordered_set<AssetId,AssetIdHash>& visited) const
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

bool GraphicsAssetSystem::change_dependencies(Record& r, std::vector<AssetId> deps)
{
    // One edge per distinct resource per owner, regardless of slot count
    std::unordered_set<AssetId,AssetIdHash> unique;
    std::erase_if(deps, [&](AssetId id){return !unique.insert(id).second;});
    for (auto id : deps)
    {
        std::unordered_set<AssetId,AssetIdHash> visited;
        auto* child = find(id);
        if (!child || depends_on(id,r.info.id,visited)) 
            return false;
        if (std::find(r.dependencies.begin(),r.dependencies.end(),id) == r.dependencies.end() && child->info.references == std::numeric_limits<uint32_t>::max()) 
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
    return replace_stream(h, m_meshes,std::move(p), std::move(s)); 
}

bool GraphicsAssetSystem::replace(TextureHandle h, TextureAsset p, AssetSource<TextureAsset> s)
{ 
    return replace_stream(h, m_textures, std::move(p), std::move(s)); 
}

AssetAvailability GraphicsAssetSystem::availability(const Record& r)
{
    if (r.info.gpu_resident) 
        return AssetAvailability::Ready;

    if (r.info.cpu_job == AssetJobState::Failed || r.info.gpu_job == AssetJobState::Failed) 
        return AssetAvailability::Failed;

    return AssetAvailability::Pending;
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
AssetAcquisition<GpuTextureView> GraphicsAssetSystem::acquire(TextureHandle h, AssetUsageContext& ctx, AssetRequest req, std::optional<TextureViewDesc> desc)
{
    auto* r = m_textures.get(h);

    if (!r)
        return {};

    using Result = AssetAcquisition<GpuTextureView>;

    const auto complete = [&](Result result) { return track_acquisition(r->info.id, ctx.consumer(), result); };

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

AssetCpuAcquisition<TextureAsset> GraphicsAssetSystem::acquire_cpu(TextureHandle h, AssetRequest req, AssetConsumer consumer)
{
    auto* record = m_textures.get(h);
    if (!record)
        return {};

    return track_acquisition(record->info.id, consumer, acquire_cpu_record(record, req), true);
}

void GraphicsAssetSystem::request(MeshHandle h, AssetRequest req)
{ 
    if (auto* r = m_meshes.get(h)) 
        demand_gpu(*r,req); 
}

void GraphicsAssetSystem::request(TextureHandle h, AssetRequest req)
{ 
    if (auto* r = m_textures.get(h)) 
        demand_gpu(*r,req); 
}

AssetConsumerUsage GraphicsAssetSystem::consumer_usage(AssetId id, AssetConsumer consumer) const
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

TextureHandle GraphicsAssetSystem::fallback_texture(MaterialTextureFallback desc)
{
    if (desc.texture.is_valid()) 
        return desc.texture;

    const auto& c = desc.rgba;
    const uint32_t key = uint32_t(c[0]) | uint32_t(c[1]) << 8 | uint32_t(c[2]) << 16 | uint32_t(c[3]) << 24;
    if (auto it = m_fallbacks.find(key); it != m_fallbacks.end()) 
        return it->second;

    TextureAsset asset;
    asset.width = asset.height = 1; asset.format = ogfx::Format::RGBA8_UNORM;
    TextureSubresource sub;
    for (auto channel : c) 
        sub.data.push_back(static_cast<std::byte>(channel));

    asset.subresources.push_back(std::move(sub));
    auto handle = create(std::move(asset), {"Material fallback", ResidencyPolicy::Pinned});
    m_fallbacks.emplace(key,handle);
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
    return {committed_cpu_bytes(),reserved_cpu_bytes(),m_mesh_backend.committed_bytes(), m_texture_backend.committed_bytes(),m_uploads.committed_bytes()};
}

void GraphicsAssetSystem::begin_frame()
{
    m_previous_usage.swap(m_current_usage);
    m_current_usage.clear();

    ++m_epoch;
    m_tracker.poll();
    for_each_stream([this](auto& r){publish_upload(r);});
    std::erase_if(m_cpu_jobs, [](auto& job){return job.collect();});
    std::erase_if(m_cpu_allocations, [](const auto& a){return a.payload.expired();});
    m_texture_backend.trim();
    m_mesh_backend.trim();
}

void GraphicsAssetSystem::schedule_cpu()
{
    struct Candidate { Record* r; int priority; uint64_t bytes; std::function<void()> start; };
    std::vector<Candidate> candidates;
    for_each_stream([&](auto& r)
    {
        if (r.cpu_epoch != m_epoch || r.cpu || r.info.cpu_job != AssetJobState::Queued) return;
        candidates.push_back({&r,score(r.cpu_priority,r.first_cpu),r.metadata.payload_bytes,[this,&r]{start_load(r);}});
    });

    std::stable_sort(candidates.begin(),candidates.end(),[](const auto& a,const auto& b){return a.priority>b.priority;});
    for (auto& c : candidates)
    {
        if (m_cpu_jobs.size() >= m_budget.max_cpu_jobs) 
            break;

        if (c.bytes > m_budget.cpu_bytes)
        { 
            c.r->info.cpu_job=AssetJobState::Failed; 
            c.r->info.error="CPU payload exceeds asset budget"; 
            continue; 
        }

        if (c.bytes > available(m_budget.cpu_bytes,committed_cpu_bytes()+reserved_cpu_bytes()))
        {
            m_cpu_admission_bytes = std::max(m_cpu_admission_bytes,c.bytes);
            m_pressure_cpu = true;
            continue;
        }

        try 
        { 
            c.start(); 
        }
        catch (const std::exception& e) 
        {
            c.r->info.cpu_job = AssetJobState::Failed;
            c.r->info.error = e.what();
        }
    }
}

void GraphicsAssetSystem::schedule_gpu()
{
    struct Candidate
    {
        Record* r;
        int priority;
        uint64_t bytes;
        std::function<void(GpuUploadManager::Batch&)> stage;
        std::function<void(GpuSubmissionTracker::Token)> submitted;
        std::function<void()> cancel;
    };

    std::vector<Candidate> candidates;

    for_each_stream(
        [&](auto& r)
        {
            if (r.gpu_epoch != m_epoch || !r.cpu || r.gpu || r.uploading || r.info.gpu_job != AssetJobState::Queued)
            {
                return;
            }

            candidates.push_back({&r,
                                  score(r.gpu_priority, r.first_gpu),
                                  r.metadata.payload_bytes,
                                  [this, &r](auto& batch)
                                  {
                                      const auto budget = available(m_budget.gpu_bytes, committed_gpu_bytes());
                                      using R = std::remove_reference_t<decltype(r)>;
                                      if constexpr (std::is_same_v<typename R::Payload, MeshAsset>)
                                      {
                                          r.uploading = m_mesh_backend.upload(*r.cpu, m_next_version++, batch, budget);
                                      }
                                      else
                                      {
                                          r.uploading =
                                              m_texture_backend.upload(*r.cpu, m_next_version++, batch, budget);
                                      }
                                  },
                                  [&r](auto token)
                                  {
                                      r.upload_token = std::move(token);

                                      r.info.gpu_job = AssetJobState::Uploading;
                                  },
                                  [&r]() { r.uploading.reset(); }});
        });

    std::stable_sort(candidates.begin(), candidates.end(), [](const auto& a, const auto& b) { return a.priority > b.priority; });

    constexpr size_t max_assets_per_batch = 64;
    uint64_t remaining = m_budget.upload_bytes_per_update;
    std::vector<Candidate*> staged;
    staged.reserve(max_assets_per_batch);

    bool batch_open = false;

    // Submit all successfully committed upload items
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

            // Every asset shares the same completion token
            for (auto* candidate : staged)
                candidate->submitted(token);
        }

        staged.clear();

        batch_open = false;
    };

    // Discard one unsuccessful upload without affecting
    // the other recorded uploads
    const auto discard = [&](Candidate& candidate)
    {
        m_uploads.discard_item();

        candidate.cancel();

        m_mesh_backend.trim();
        m_texture_backend.trim();
    };

    try
    {
        size_t i = 0;

        while (i < candidates.size() && remaining)
        {
            auto& candidate = candidates[i];
            const bool oversized = candidate.bytes > m_budget.upload_bytes_per_update;

            // Allow one oversized upload when no upload
            // budget has been consumed in this update
            if (candidate.bytes > remaining && (!oversized || remaining != m_budget.upload_bytes_per_update))
            {
                ++i;

                continue;
            }

            auto* item = batch_open ? m_uploads.begin_item() : m_uploads.begin();

            // All upload contexts are in flight
            if (!item)
                break;

            batch_open = true;

            try
            {
                candidate.stage(*item);

                m_uploads.commit_item();

                staged.push_back(&candidate);

                remaining = candidate.bytes >= remaining ? 0 : remaining - candidate.bytes;
            }
            catch (const StagingBudgetDeferred&)
            {
                discard(candidate);

                const bool has_work = !staged.empty();

                flush();

                // No work was committed to this batch
                // Wait for other submissions to complete
                if (!has_work)
                    break;

                // Retry the same asset in a fresh batch
                continue;
            }
            catch (const asset_detail::BudgetDeferred& e)
            {
                discard(candidate);

                candidate.r->info.error = e.what();

                m_gpu_admission_bytes = std::max(m_gpu_admission_bytes, candidate.bytes);

                m_pressure_gpu = true;
            }
            catch (const std::exception& e)
            {
                discard(candidate);

                candidate.r->info.gpu_job = AssetJobState::Failed;

                candidate.r->info.error = e.what();
            }

            ++i;

            if (staged.size() >= max_assets_per_batch)
                flush();
        }

        // Submit the final partially filled batch
        flush();
    }
    catch (...)
    {
        // A submission or batch-management failure must
        // invalidate every unsubmitted representation
        m_uploads.cancel();

        for (auto* candidate : staged)
            candidate->cancel();

        m_mesh_backend.trim();

        m_texture_backend.trim();

        throw;
    }
}

void GraphicsAssetSystem::evict()
{
    const auto now = AssetClock::now();
    auto threshold = [](uint64_t budget, uint64_t percent){return budget/100*percent;};
    auto cpu_used = [&]{return committed_cpu_bytes()+reserved_cpu_bytes();};
    auto gpu_used = [&]{return committed_gpu_bytes();};
    if (cpu_used() >= threshold(m_budget.cpu_bytes,90)) 
        m_pressure_cpu = true;
    if (gpu_used() >= threshold(m_budget.gpu_bytes,90)) 
        m_pressure_gpu = true;
    struct Candidate { int tier; AssetClock::time_point last; bool expired; std::function<void()> evict; };
    std::vector<Candidate> cpu,gpu;
    for_each_stream([&](auto& r)
    {
        if (r.info.options.policy == ResidencyPolicy::Pinned) 
            return;

        bool minimum = r.info.references && r.info.options.policy == ResidencyPolicy::KeepMinimum;
        const int tier = minimum ? 2 : r.info.references ? 1 : 0;
        if (r.cpu && r.source && r.cpu_epoch != m_epoch && r.cpu.use_count() == 1 && !r.uploading)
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
            gpu.push_back({tier, r.last_gpu, now - r.last_gpu >= (minimum ? m_budget.minimum_idle : m_budget.gpu_idle), [&r]
                           {
                               r.gpu.reset();
                               r.info.gpu_resident = false;
                               r.info.gpu_bytes = 0;
                           }});
        }
    });

    auto order = [](const Candidate& a, const Candidate& b) { return std::tie(a.tier, a.last) < std::tie(b.tier, b.last); };
    std::sort(cpu.begin(), cpu.end(), order);
    std::sort(gpu.begin(), gpu.end(), order);
    const auto cpu_target = std::min(threshold(m_budget.cpu_bytes, 80), available(m_budget.cpu_bytes, m_cpu_admission_bytes));
    const auto gpu_target = std::min(threshold(m_budget.gpu_bytes, 80), available(m_budget.gpu_bytes, m_gpu_admission_bytes));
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
    // Persistent pins require GPU residency. KeepMinimum is a retention
    // preference after first use, not a prefetch of every scene reference.
    for_each_stream([this](auto& r)
        {
            if (r.info.options.policy == ResidencyPolicy::Pinned)
                demand_gpu(r, {AssetPriority::Critical, false});
            if (r.cpu_epoch != m_epoch && r.info.cpu_job == AssetJobState::Queued)
                r.info.cpu_job = AssetJobState::Idle;
            if (r.gpu_epoch != m_epoch && r.info.gpu_job == AssetJobState::Queued)
                r.info.gpu_job = AssetJobState::Idle;
        });

    evict();
    schedule_cpu();
    schedule_gpu();
}

void GraphicsAssetSystem::drain()
{
    m_uploads.drain(); m_tracker.drain();

}

} // namespace omega
