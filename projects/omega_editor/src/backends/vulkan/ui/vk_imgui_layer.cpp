#include "vk_imgui_layer.hpp"

#include <ogfx/backends/vulkan/vulkan_access.hpp>
#include <ogfx/image_view.hpp>

#include <oplatform/backends/glfw/glfw_access.hpp>

#include <omega/platform/platform_system.hpp>
#include <omega_graphics/graphics_system.hpp>

#include <omega_editor/rendering/ui_feature.hpp>
#include <omega_editor/ui/style.hpp>
#include <omega_editor/ui/fonts.hpp>

#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_vulkan.h>

#include <stdexcept>

namespace omega_editor
{

ImGuiLayer::ImGuiLayer() : m_impl(std::make_unique<Impl>()) {}

ImGuiLayer::~ImGuiLayer()
{
    shutdown();
}

void ImGuiLayer::initialize(omega::PlatformSystem& platform, omega::GraphicsSystem& graphics,
                            UIFeature& ui_render_feature)
{
    // Every UIFeature uses a single color attachment with one sample
    // Keep the existing backend and registered textures when replacing a graph
    if (m_initialized)
    {
        if (m_impl->render_pass_format != graphics.swapchain().format())
            throw std::logic_error("Incompatible ImGui render pass format");
        return;
    }

    // Create ImGui context
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();

    // Apply style
    style::apply(ImGui::GetStyle());
    const std::filesystem::path asset_dir = OMEGA_ASSET_DIR;
    const std::filesystem::path fonts_path = asset_dir / "fonts";
    fonts::initialize(fonts_path);

    // Initialize GLFW backend
    ImGui_ImplGlfw_InitForVulkan(oplatform::glfw::GLFWAccess::window_handle(platform.window()), true);

    // Initialize Vulkan backend
    ImGui_ImplVulkan_InitInfo init_info{};

    ogfx::Device& device = graphics.device();
    ogfx::Queue& graphics_queue = device.queue(ogfx::QueueType::Graphics);

    init_info.ApiVersion = VK_API_VERSION_1_3;
    init_info.Instance = ogfx::vulkan::VulkanAccess::instance(graphics.instance());
    init_info.PhysicalDevice = ogfx::vulkan::VulkanAccess::physical_device(graphics.physical_device());
    init_info.Device = ogfx::vulkan::VulkanAccess::device(device);
    init_info.QueueFamily = ogfx::vulkan::VulkanAccess::queue_family_index(graphics_queue);
    init_info.Queue = ogfx::vulkan::VulkanAccess::queue(graphics_queue);

    // Let the ImGui Vulkan backend manage its descriptor pool
    constexpr uint32_t descriptor_pool_size = 1000;
    init_info.DescriptorPoolSize = descriptor_pool_size;
    init_info.MinImageCount = 2;
    init_info.ImageCount = graphics.swapchain().image_count();

    auto node = ui_render_feature.get_node();

    // The backend can outlive the graph used to initialize it. Give it a
    // compatible render pass with a stable lifetime, including on rebuilds
    m_impl->render_pass = std::make_unique<ogfx::RenderPass>(device, node->descriptor().render_pass_desc);
    m_impl->render_pass_format = graphics.swapchain().format();
    init_info.PipelineInfoMain.RenderPass = ogfx::vulkan::VulkanAccess::render_pass(*m_impl->render_pass);
    init_info.PipelineInfoMain.Subpass = 0;
    init_info.PipelineInfoMain.MSAASamples = VK_SAMPLE_COUNT_1_BIT;

    ImGui_ImplVulkan_Init(&init_info);

    m_graphics = &graphics;

    // Create a shared sampler for registered ImGui images
    VkSamplerCreateInfo sampler_info{};
    sampler_info.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
    sampler_info.magFilter = VK_FILTER_LINEAR;
    sampler_info.minFilter = VK_FILTER_LINEAR;
    sampler_info.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
    sampler_info.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    sampler_info.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    sampler_info.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    sampler_info.maxLod = VK_LOD_CLAMP_NONE;

    if (vkCreateSampler(init_info.Device, &sampler_info, nullptr, &m_impl->image_sampler) != VK_SUCCESS)
        throw std::runtime_error("Failed to create ImGui image sampler");

    m_initialized = true;
}

void ImGuiLayer::begin_frame()
{
    ImGui_ImplVulkan_NewFrame();
    ImGui_ImplGlfw_NewFrame();

    ImGui::NewFrame();
}

void ImGuiLayer::end_frame()
{
    ImGui::Render();
}

void ImGuiLayer::render(ogfx::CommandBuffer& command_buffer)
{
    ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(), ogfx::vulkan::VulkanAccess::command_buffer(command_buffer));
}

void ImGuiLayer::shutdown()
{
    if (!m_impl || !m_initialized)
        return;

    m_graphics->wait();

    ImGui_ImplVulkan_Shutdown();
    m_impl->render_pass.reset();
    m_impl->render_pass_format = ogfx::Format::Undefined;

    if (m_impl->image_sampler != VK_NULL_HANDLE)
    {
        vkDestroySampler(ogfx::vulkan::VulkanAccess::device(m_graphics->device()), m_impl->image_sampler, nullptr);
        m_impl->image_sampler = VK_NULL_HANDLE;
    }

    ImGui_ImplGlfw_Shutdown();

    ImGui::DestroyContext();

    m_graphics = nullptr;
    m_initialized = false;
}

std::optional<ImTextureID> ImGuiLayer::register_image(const ogfx::ImageView& view)
{
    if (!m_initialized)
        return std::nullopt;

    const VkDescriptorSet descriptor = ImGui_ImplVulkan_AddTexture(
        m_impl->image_sampler, ogfx::vulkan::VulkanAccess::image_view(view), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);

    if (descriptor == VK_NULL_HANDLE)
        return std::nullopt;

    return (ImTextureID)descriptor;
}

void ImGuiLayer::unregister_image(ImTextureID texture)
{
    ImGui_ImplVulkan_RemoveTexture((VkDescriptorSet)texture);
}

} // namespace omega_editor
