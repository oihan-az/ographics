#ifndef OMEGA_GRAPHICS_SYSTEM_HPP
#define OMEGA_GRAPHICS_SYSTEM_HPP

#include <ogfx/instance.hpp>
#include <ogfx/physical_device.hpp>
#include <ogfx/device.hpp>
#include <ogfx/surface.hpp>
#include <ogfx/resource_allocator.hpp>
#include <ogfx/swapchain.hpp>

#include <orenderer/renderer.hpp>

#include <omega_graphics/assets/graphics_asset_system.hpp>
#include <omega_graphics/assets/graphics_asset_usage_system.hpp>
#include <omega_graphics/pipelines/scene_pipeline_registry.hpp>

#include <omega/core/performance/performance_system.hpp>
#include <omega_graphics/performance/gpu_memory_monitor.hpp>

#include <memory>
#include <vector>

namespace ogfx
{

class Fence;
class Semaphore;

} // namespace ogfx

namespace oplatform
{

class Runtime;
class Window;

} // namespace oplatform

namespace omega
{

class ComponentSystem;

class GraphicsSystem
{
  public:
    GraphicsSystem(const std::string& application_name, uint32_t max_frames_in_flight, oplatform::Runtime& runtime,
                   oplatform::Window& window, EventSystem& events, ComponentSystem& components,
                   PerformanceSystem& performance);
    ~GraphicsSystem();

    bool start_frame();
    void maintain_assets();
    void end_frame();

    void initialize();
    void update();
    void render();
    void wait();
    void wait_rendered_frame() { wait_frame(); }

    uint32_t current_frame() const;
    uint32_t current_image_index() const;
    uint32_t max_frames_in_flight() const;

    bool needs_swapchain_recreation() const;
    void recreate_swapchain(uint32_t width, uint32_t height);

    ogfx::Swapchain& swapchain();

    orenderer::Renderer& renderer();

    ScenePipelineRegistry& scene_pipelines() { return m_scene_pipelines; }
    const ScenePipelineRegistry& scene_pipelines() const { return m_scene_pipelines; }

    GraphicsAssetSystem& assets() { return m_assets; }
    const GraphicsAssetSystem& assets() const { return m_assets; }
    GpuSubmissionTracker& submissions() { return m_submissions; }
    GraphicsAssetUsageSystem& asset_usage() { return m_asset_usage; }

    ogfx::Instance& instance();
    ogfx::PhysicalDevice& physical_device();
    ogfx::Device& device();
    ogfx::ResourceAllocator& resource_allocator();

    MeshHandle sphere_mesh() const;

    ogfx::CommandBuffer& current_command_buffer();

    const GpuMemoryMonitor& gpu_memory_monitor() const;

  private:
    struct Frame
    {
        std::unique_ptr<ogfx::CommandPool> command_pool;
        std::unique_ptr<ogfx::CommandBuffer> command_buffer;

        std::unique_ptr<ogfx::Semaphore> image_available;
        GpuSubmissionTracker::Token in_flight;
    };

    const uint32_t m_max_frames_in_flight = 0;
    uint32_t m_current_frame = 0;
    uint32_t m_current_image_index = 0;
    uint64_t m_frame_index = 0;

    ogfx::AcquireResult m_frame_acquired;
    bool m_recreate_swapchain = false;

    ogfx::Instance m_instance;
    ogfx::Surface m_surface;
    ogfx::PhysicalDevice m_physical_device;
    ogfx::Device m_device;
    ogfx::Swapchain m_swapchain;
    ogfx::ResourceAllocator m_resource_allocator;

    std::vector<Frame> m_frames;
    std::vector<std::unique_ptr<ogfx::Semaphore>> m_render_finished;

    GpuSubmissionTracker m_submissions;
    GraphicsAssetSystem m_assets;
    GraphicsAssetUsageSystem m_asset_usage;
    ScenePipelineRegistry m_scene_pipelines;
    orenderer::Renderer m_renderer;
    MeshHandle m_sphere_mesh;

    void wait_frame();

    PerformanceSystem& m_performance;

    GpuMemoryMonitor m_gpu_memory_monitor;
};

} // namespace omega

#endif // OMEGA_GRAPHICS_SYSTEM_HPP
