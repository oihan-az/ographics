#include <omega_graphics/graphics_system.hpp>
#include <omega_graphics/assets/rendering/asset_prepared_pipeline.hpp>
#include <omega_graphics/mesh/mesh_primitives.hpp>
#include <omega_graphics/rendering/asset_consumer.hpp>

#include <oplatform/runtime.hpp>
#include <oplatform/window.hpp>

#include <ogfx/instance.hpp>
#include <ogfx/fence.hpp>
#include <ogfx/semaphore.hpp>
#include <ogfx/command_pool.hpp>

#include <array>
#include <cstring>
#include <stdexcept>
#include <utility>

namespace omega
{

namespace
{

ogfx::DeviceFeature scene_device_features(const ogfx::PhysicalDevice& physical_device)
{
    auto features = ogfx::DeviceFeature::DescriptorIndexing | ogfx::DeviceFeature::MultiDrawIndirect |
                    ogfx::DeviceFeature::DrawIndirectFirstInstance;

    if (physical_device.supports_non_solid_fill())
        features |= ogfx::DeviceFeature::NonSolidFill;

    if (physical_device.supports_smooth_lines())
        features |= ogfx::DeviceFeature::SmoothLines;

    return features;
}

} // namespace

GraphicsSystem::GraphicsSystem(const std::string& application_name, uint32_t max_frames_in_flight,
                               oplatform::Runtime& runtime, oplatform::Window& window, EventSystem& events,
                               ComponentSystem& components, PerformanceSystem& performance)
    : m_instance(ogfx::InstanceDesc{.application_name = application_name.c_str(),
                                    .engine_name = "Omega Engine",
                                    .extensions =
                                        ogfx::InstanceExtension::DebugUtils | runtime.required_instance_extensions()}),
      m_surface(window.create_surface(m_instance)),
      m_physical_device(m_instance.pick_physical_device(m_instance.enumerate_physical_devices())),
      m_device(m_physical_device, ogfx::DeviceDesc{.features = scene_device_features(m_physical_device)}, &m_surface),
      m_swapchain(m_physical_device, m_device, m_surface,
                  ogfx::SwapchainDesc{.width = window.width(),
                                      .height = window.height(),
                                      .format = ogfx::Format::RGBA8_UNORM,
                                      .present_mode = ogfx::PresentMode::Immediate,
                                      .image_count = 3}),
      m_resource_allocator(m_device),
      m_max_frames_in_flight(std::max(max_frames_in_flight, 1u)),
      m_submissions(m_device),
      m_assets(m_physical_device, m_device, m_submissions),
      m_asset_usage(components, events, m_assets),
      m_renderer(m_physical_device, m_device, m_resource_allocator),
      m_performance(performance)
{
    // Frame sync
    m_frames.resize(m_max_frames_in_flight);
    for (Frame& frame : m_frames)
    {
        ogfx::CommandPoolDesc pool_desc;
        pool_desc.transient = false;
        pool_desc.resettable = true;

        frame.command_pool =
            std::make_unique<ogfx::CommandPool>(m_device, m_device.queue(ogfx::QueueType::Graphics), pool_desc);
        frame.command_buffer = std::make_unique<ogfx::CommandBuffer>(*frame.command_pool);
        frame.image_available = std::make_unique<ogfx::Semaphore>(m_device);
    }

    m_render_finished.reserve(m_swapchain.image_count());
    for (uint32_t i = 0; i < m_swapchain.image_count(); ++i)
    {
        m_render_finished.push_back(std::make_unique<ogfx::Semaphore>(m_device));
    }

    // Profiling
    const auto timestamp_properties =
        m_physical_device.timestamp_properties(m_device.queue_index(ogfx::QueueType::Graphics));
    m_renderer.configure_profiling(m_max_frames_in_flight, timestamp_properties);
}

GraphicsSystem::~GraphicsSystem()
{
    wait();
}

bool GraphicsSystem::start_frame()
{
    m_gpu_memory_monitor.update(m_physical_device);

    ScopedCpuTimer timer(m_performance, "Graphics Start Frame");

    {
        ScopedCpuTimer timer(m_performance, "Wait Frame");
        wait_frame();
    }

    {
        ScopedCpuTimer timer(m_performance, "Collect GPU Timings");
        m_renderer.collect_timings(m_current_frame);
    }

    {
        ScopedCpuTimer timer(m_performance, "Collect Asset Work");
        m_assets.begin_frame();
    }

    Frame& frame = m_frames[m_current_frame];

    {
        ScopedCpuTimer timer(m_performance, "Acquire Swapchain Image");

        m_frame_acquired = m_swapchain.acquire_next_image(*frame.image_available);
    }

    if (m_frame_acquired.status == ogfx::PresentResult::OutOfDate)
    {
        m_recreate_swapchain = true;
        m_assets.update();
        return false;
    }

    m_current_image_index = m_frame_acquired.image_index;

    // A suboptimal acquisition is usable
    // Consume its semaphore through rendering before requesting recreation
    return true;
}

void GraphicsSystem::maintain_assets()
{
    // CPU jobs and upload fences do not depend on swapchain acquisition
    m_assets.begin_frame();
    m_assets.update();
}

void GraphicsSystem::end_frame()
{
    m_current_frame = (m_current_frame + 1) % m_max_frames_in_flight;
}

void GraphicsSystem::initialize()
{
    m_sphere_mesh = m_assets.create(create_sphere_mesh(), {"Preview sphere", ResidencyPolicy::Pinned},
                                    [] { return create_sphere_mesh(); });
    m_assets.request(m_sphere_mesh, {AssetPriority::Critical, false});
    m_assets.update();
    m_assets.drain();
    m_assets.begin_frame();
}

MeshHandle GraphicsSystem::sphere_mesh() const
{
    return m_sphere_mesh;
}

void GraphicsSystem::update()
{
    ScopedCpuTimer timer(m_performance, "Graphics Asset References");
    m_asset_usage.update();
}

void GraphicsSystem::render()
{
    ScopedCpuTimer timer(m_performance, "Graphics Render");

    if (m_frame_acquired.status == ogfx::PresentResult::OutOfDate)
        return;

    Frame& frame = m_frames[m_current_frame];
    AssetUsageContext usage{typeid(DefaultAssetConsumer)};
    {
        ScopedCpuTimer timer(m_performance, "Render Preparation");
        if (auto* pipeline = dynamic_cast<AssetPreparedPipeline*>(m_renderer.active_pipeline()))
            pipeline->prepare(usage);
    }
    {
        ScopedCpuTimer timer(m_performance, "Asset Scheduling");
        m_assets.update();
    }
    {
        ScopedCpuTimer timer(m_performance, "Renderer Execute");

        m_renderer.execute(*frame.command_buffer, m_current_frame, m_frame_index);
    }

    {
        ScopedCpuTimer timer(m_performance, "Graphics Submission");

        ogfx::SubmitDesc submit_desc;
        submit_desc.command_buffers.push_back(frame.command_buffer.get());
        submit_desc.wait_semaphores.push_back(
            {frame.image_available.get(), ogfx::PipelineStage::ColorAttachmentOutput});
        submit_desc.signal_semaphores.push_back(m_render_finished[m_current_image_index].get());
        frame.in_flight =
            m_submissions.submit(m_device.queue(ogfx::QueueType::Graphics), std::move(submit_desc), std::move(usage));

        ++m_frame_index;
    }

    {
        ScopedCpuTimer timer(m_performance, "Graphics Present");

        ogfx::PresentResult present_result =
            m_device.queue(ogfx::QueueType::Present)
                .present(m_swapchain, m_current_image_index, *m_render_finished[m_current_image_index]);

        if (present_result == ogfx::PresentResult::OutOfDate || present_result == ogfx::PresentResult::Suboptimal ||
            m_frame_acquired.status == ogfx::PresentResult::Suboptimal)
        {
            m_recreate_swapchain = true;
        }
    }
}

void GraphicsSystem::wait()
{
    m_device.wait_idle();
    m_assets.drain();
}

void GraphicsSystem::wait_frame()
{
    m_submissions.wait(m_frames[m_current_frame].in_flight);
}

uint32_t GraphicsSystem::current_frame() const
{
    return m_current_frame;
}

uint32_t GraphicsSystem::current_image_index() const
{
    return m_current_image_index;
}

uint32_t GraphicsSystem::max_frames_in_flight() const
{
    return m_max_frames_in_flight;
}

bool GraphicsSystem::needs_swapchain_recreation() const
{
    return m_recreate_swapchain;
}

void GraphicsSystem::recreate_swapchain(uint32_t width, uint32_t height)
{
    wait();

    for (uint32_t i = 0; i < m_max_frames_in_flight; ++i)
        m_renderer.collect_timings(i);

    m_swapchain.recreate(width, height);
    m_render_finished.clear();
    for (uint32_t i = 0; i < m_swapchain.image_count(); ++i)
        m_render_finished.push_back(std::make_unique<ogfx::Semaphore>(m_device));
    m_renderer.on_swapchain_recreated();
    m_recreate_swapchain = false;
}

ogfx::Swapchain& GraphicsSystem::swapchain()
{
    return m_swapchain;
}

orenderer::Renderer& GraphicsSystem::renderer()
{
    return m_renderer;
}

ogfx::Instance& GraphicsSystem::instance()
{
    return m_instance;
}

ogfx::PhysicalDevice& GraphicsSystem::physical_device()
{
    return m_physical_device;
}

ogfx::Device& GraphicsSystem::device()
{
    return m_device;
}

ogfx::ResourceAllocator& GraphicsSystem::resource_allocator()
{
    return m_resource_allocator;
}

ogfx::CommandBuffer& GraphicsSystem::current_command_buffer()
{
    return *m_frames[m_current_frame].command_buffer;
}

const GpuMemoryMonitor& GraphicsSystem::gpu_memory_monitor() const
{
    return m_gpu_memory_monitor;
}

} // namespace omega
