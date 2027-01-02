#ifndef OMEGA_GRAPHICS_ASSET_SYSTEM_HPP
#define OMEGA_GRAPHICS_ASSET_SYSTEM_HPP

#include <omega_graphics/assets/core/asset_pool.hpp>
#include <omega_graphics/assets/assets/mesh/mesh_metadata.hpp>
#include <omega_graphics/assets/assets/mesh/mesh_backend.hpp>
#include <omega_graphics/assets/assets/texture/texture_metadata.hpp>
#include <omega_graphics/assets/assets/texture/texture_backend.hpp>
#include <omega_graphics/assets/residency/asset_budget.hpp>
#include <omega_graphics/assets/loading/asset_source.hpp>
#include <omega_graphics/assets/loading/cpu_load_workers.hpp>
#include <omega_graphics/assets/acquisition/asset_acquisition.hpp>
#include <omega_graphics/assets/residency/budget_deferred.hpp>
#include <omega_graphics/assets/assets/material/resolved_material.hpp>
#include <omega_graphics/assets/acquisition/asset_consumer_usage.hpp>
#include <omega_graphics/assets/loading/stream_read_chunk.hpp>
#include <omega_graphics/assets/assets/mesh/mesh_payload_region.hpp>
#include <omega_graphics/assets/assets/texture/texture_payload_region.hpp>
#include <omega_graphics/assets/upload/asset_streaming_info.hpp>
#include <omega_graphics/material/material_traits.hpp>
#include <omega_graphics/material/material_handle.hpp>
#include <omega_graphics/mesh/mesh_handle.hpp>
#include <omega_graphics/mesh/mesh_asset.hpp>
#include <omega_graphics/texture/texture_handle.hpp>
#include <omega_graphics/texture/texture_asset.hpp>

#include <functional>
#include <future>
#include <unordered_map>
#include <unordered_set>
#include <optional>
#include <deque>

namespace omega
{

class GraphicsAssetSystem
{
    using Record = asset_detail::Record;

    template <typename TPayload, typename TMetadata, typename TGpu, typename TUpload> struct StreamRecord : Record
    {
        using Payload = TPayload;

        TMetadata metadata;

        AssetSource<TPayload> source;

        std::shared_ptr<const TPayload> cpu;
        std::shared_ptr<TGpu> gpu;

        std::optional<TUpload> uploading;

        GpuSubmissionTracker::Token upload_token;

        std::deque<std::shared_ptr<asset_detail::StreamReadChunk>> reads;
    };

    using MeshRecord = StreamRecord<MeshAsset, MeshMetadata, GpuMeshRepresentation, asset_detail::MeshUploadState>;
    using TextureRecord =
        StreamRecord<TextureAsset, TextureMetadata, GpuTextureRepresentation, asset_detail::TextureUploadState>;
    template <typename T> struct MaterialRecord : Record
    {
        T value;
    };
    template <typename T> using MaterialPool = asset_detail::Pool<MaterialHandle<T>, MaterialRecord<T>>;

  public:
    class MaterialBatch
    {
      public:
        MaterialBatch(GraphicsAssetSystem& assets, AssetUsageContext& usage, AssetRequest request = {})
            : m_assets(assets), m_usage(usage), m_request(request)
        {
        }

        template <typename T> const ResolvedMaterial& acquire(MaterialHandle<T> handle)
        {
            return resolve(handle, m_request.allow_fallback);
        }

      private:
        friend class GraphicsAssetSystem;

        template <typename T> const ResolvedMaterial& resolve(MaterialHandle<T> handle, bool allow_default);

        GraphicsAssetSystem& m_assets;
        AssetUsageContext& m_usage;
        AssetRequest m_request;

        using Results = std::unordered_map<ErasedHandle, ResolvedMaterial, ErasedHandleHash>;

        Results m_results;
        Results m_missing_roots;
    };

    GraphicsAssetSystem(const ogfx::PhysicalDevice&, ogfx::Device&, GpuSubmissionTracker&, AssetBudget = {});
    ~GraphicsAssetSystem();
    GraphicsAssetSystem(const GraphicsAssetSystem&) = delete;
    GraphicsAssetSystem& operator=(const GraphicsAssetSystem&) = delete;

    MeshHandle create(MeshAsset payload, AssetOptions = {}, AssetSource<MeshAsset> = {});
    TextureHandle create(TextureAsset payload, AssetOptions = {}, AssetSource<TextureAsset> = {});
    MeshHandle create(MeshMetadata metadata, AssetSource<MeshAsset> source, AssetOptions = {});
    TextureHandle create(TextureMetadata metadata, AssetSource<TextureAsset> source, AssetOptions = {});
    template <typename T> MaterialHandle<T> create(T material, AssetOptions = {});
    template <typename T> MaterialHandle<T> duplicate(MaterialHandle<T> handle, AssetOptions options)
    {
        const auto* value = get(handle);
        if (!value)
            throw std::invalid_argument("Invalid material handle");
        return create(T(*value), std::move(options));
    }

    void set_listed(ErasedHandle id, bool listed);
    bool destroy(ErasedHandle id);
    bool retain(ErasedHandle id, AssetReferenceKind kind = AssetReferenceKind::External);
    bool release(ErasedHandle id, AssetReferenceKind kind = AssetReferenceKind::External);
    bool set_policy(ErasedHandle, ResidencyPolicy);
    bool rename(ErasedHandle id, std::string name);
    bool retry(ErasedHandle);
    template <typename THandle> bool destroy(THandle h) { return destroy(ErasedHandle::from(h)); }
    template <typename THandle> bool retain(THandle h, AssetReferenceKind kind = AssetReferenceKind::External)
    {
        return retain(ErasedHandle::from(h));
    }
    template <typename THandle> bool release(THandle h, AssetReferenceKind kind = AssetReferenceKind::External)
    {
        return release(ErasedHandle::from(h));
    }
    template <typename THandle> bool set_policy(THandle h, ResidencyPolicy p)
    {
        return set_policy(ErasedHandle::from(h), p);
    }
    const AssetInfo* inspect(ErasedHandle id) const;
    uint64_t dependency_revision(ErasedHandle id) const;
    template <typename THandle> const AssetInfo* inspect(THandle h) const { return inspect(ErasedHandle::from(h)); }
    const MeshMetadata* metadata(MeshHandle) const;
    const TextureMetadata* metadata(TextureHandle) const;

    // Synchronous persistence snapshots; no GPU readback or residency changes
    MeshAsset snapshot(MeshHandle) const;
    TextureAsset snapshot(TextureHandle) const;
    template <typename T> const T* get(MaterialHandle<T>) const;
    template <typename T> bool replace(MaterialHandle<T>, T value);
    bool replace(MeshHandle, MeshAsset, AssetSource<MeshAsset> = {});
    bool replace(TextureHandle, TextureAsset, AssetSource<TextureAsset> = {});

    template <typename TCallback> void for_each_mesh(TCallback&& f) const;
    template <typename TCallback> void for_each_texture(TCallback&& f) const;
    template <typename T, typename TCallback> void for_each_material(TCallback&& f) const;

    AssetAcquisition<GpuMeshDrawData> acquire(MeshHandle, AssetUsageContext&, AssetRequest = {});
    AssetAcquisition<GpuTextureView> acquire(TextureHandle, AssetUsageContext&, AssetRequest = {},
                                             std::optional<TextureViewDesc> = {});
    template <typename T> ResolvedMaterial acquire(MaterialHandle<T>, AssetUsageContext&, AssetRequest = {});
    AssetCpuAcquisition<MeshAsset> acquire_cpu(MeshHandle, AssetRequest = {}, AssetConsumer = typeid(void));
    AssetCpuAcquisition<TextureAsset> acquire_cpu(TextureHandle, AssetRequest = {}, AssetConsumer = typeid(void));
    void request(MeshHandle, AssetRequest = {});
    void request(TextureHandle, AssetRequest = {});
    template <typename T> void register_material_type();
    template <typename T> void set_default_material(MaterialHandle<T>);

    AssetConsumerUsage consumer_usage(ErasedHandle id, AssetConsumer consumer) const;
    template <typename THandle> AssetConsumerUsage consumer_usage(THandle handle, AssetConsumer consumer) const
    {
        return consumer_usage(ErasedHandle::from(handle), consumer);
    }

    std::optional<AssetStreamingInfo> streaming_info(ErasedHandle id) const;

    template <typename THandle> std::optional<AssetStreamingInfo> streaming_info(THandle handle) const
    {
        return streaming_info(ErasedHandle::from(handle));
    }

    void begin_frame();
    void update();
    void drain();
    AssetMemoryStats memory_stats() const;
    AssetBudget& budget() { return m_budget; }
    const AssetBudget& budget() const { return m_budget; }
    GpuUploadManager& uploads() { return m_uploads; }

  private:
    struct CpuJob
    {
        uint64_t reserved = 0;
        std::function<bool()> collect;
    };
    struct CpuAllocation
    {
        std::weak_ptr<const void> payload;
        uint64_t bytes;
    };
    template <typename TCallback> void for_each_stream(TCallback&& f);
    template <typename TCallback> void for_each_stream(TCallback&& f) const;
    template <typename TRecord, typename TPayload> void install_cpu(TRecord&, TPayload&&);
    template <typename TRecord> bool start_load(TRecord&);
    template <typename TRecord> void publish_upload(TRecord&);
    template <typename TRecord> void demand_cpu(TRecord&, AssetRequest);
    template <typename TRecord> void demand_gpu(TRecord&, AssetRequest);
    template <typename TRecord>
    AssetCpuAcquisition<typename TRecord::Payload> acquire_cpu_record(TRecord*, AssetRequest);
    template <typename TRecord, typename THandle, typename TPayload>
    bool replace_stream(THandle, asset_detail::Pool<THandle, TRecord>&, TPayload, AssetSource<TPayload>);
    template <typename T> MaterialPool<T>& material_pool();
    template <typename T> const MaterialPool<T>* find_material_pool() const;
    template <typename T> std::vector<ErasedHandle> dependencies(const T&) const;
    bool change_dependencies(Record&, std::vector<ErasedHandle>);
    bool depends_on(ErasedHandle from, ErasedHandle target,
                    std::unordered_set<ErasedHandle, ErasedHandleHash>& visited) const;
    Record* find(ErasedHandle);
    const Record* find(ErasedHandle) const;
    asset_detail::IPool* find_pool(std::type_index);
    const asset_detail::IPool* find_pool(std::type_index) const;
    TextureHandle fallback_texture(MaterialTextureFallback);
    template <typename T>
    ResolvedMaterial resolve_material(MaterialHandle<T>, AssetUsageContext&, AssetRequest, bool allow_default,
                                      MaterialBatch* batch = nullptr);
    template <typename T>
    ResolvedMaterial resolve_material_impl(MaterialHandle<T>, AssetUsageContext&, AssetRequest, bool allow_default,
                                           MaterialBatch* batch);
    void schedule_cpu();
    void schedule_gpu();
    void evict();
    uint64_t committed_gpu_bytes() const;
    uint64_t committed_cpu_bytes() const;
    uint64_t reserved_cpu_bytes() const;
    template <typename TRecord> static AssetAvailability availability(const TRecord&);

    template <typename T> T track_acquisition(ErasedHandle id, AssetConsumer consumer, T result, bool cpu = false);

    template <typename TRecord> static AssetStreamingInfo describe_streaming(const TRecord& record);

    GpuSubmissionTracker& m_tracker;
    AssetBudget m_budget;
    GpuUploadManager m_uploads;
    asset_detail::MeshBackend m_mesh_backend;
    asset_detail::TextureBackend m_texture_backend;
    asset_detail::Pool<MeshHandle, MeshRecord> m_meshes;
    asset_detail::Pool<TextureHandle, TextureRecord> m_textures;
    std::unordered_map<std::type_index, std::unique_ptr<asset_detail::IPool>> m_materials;
    std::unordered_map<std::type_index, ErasedHandle> m_default_materials;
    std::unordered_map<uint32_t, TextureHandle> m_fallbacks;
    std::vector<CpuJob> m_cpu_jobs;
    asset_detail::CpuLoadWorkers m_cpu_workers;
    std::vector<CpuAllocation> m_cpu_allocations;
    uint64_t m_epoch = 1;
    uint64_t m_next_version = 1;
    uint64_t m_cpu_admission_bytes = 0;
    uint64_t m_gpu_admission_bytes = 0;
    bool m_pressure_cpu = false;
    bool m_pressure_gpu = false;

    using ConsumerUsageMap = std::unordered_map<AssetConsumer, AssetConsumerUsage>;
    using AssetUsageMap = std::unordered_map<ErasedHandle, ConsumerUsageMap, ErasedHandleHash>;
    AssetUsageMap m_current_usage;
    AssetUsageMap m_previous_usage;

    template <typename TRecord> void ensure_upload(TRecord& record);

    template <typename TRecord>
    static asset_detail::UploadChunk plan_upload(const TRecord& record, asset_detail::UploadCursor cursor,
                                                 uint64_t limit);

    template <typename TRecord>
    void record_upload(TRecord& record, const asset_detail::UploadChunk& chunk, std::span<const std::byte> bytes,
                       GpuUploadManager::Batch& batch);

    template <typename TRecord> bool queue_stream_read(TRecord& record);

    template <typename TRecord> static void clear_stream_reads(TRecord& record);

    template <typename TRecord> static void abort_upload(TRecord& record);

    void schedule_stream_reads();

    std::shared_ptr<std::atomic<uint64_t>> m_streaming_reserved = std::make_shared<std::atomic<uint64_t>>(0);
};
} // namespace omega

#include <omega_graphics/assets/graphics_asset_system.tpp>

#endif // OMEGA_GRAPHICS_ASSET_SYSTEM_HPP
