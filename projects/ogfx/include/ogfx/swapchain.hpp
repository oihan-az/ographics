#ifndef OGFX_SWAPCHAIN_HPP
#define OGFX_SWAPCHAIN_HPP

#include <ogfx/format.hpp>
#include <ogfx/present_mode.hpp>
#include <ogfx/present_result.hpp>

#include <ogfx/image.hpp>
#include <ogfx/image_view.hpp>

#include <cstdint>
#include <memory>
#include <vector>
#include <stdexcept>

namespace ogfx
{

namespace vulkan
{
class VulkanAccess;
} // namespace vulkan

class PhysicalDevice;
class Device;
class Surface;
class Semaphore;

struct AcquireResult
{
    PresentResult status = PresentResult::Success;
    uint32_t image_index = 0;
};

struct SwapchainDesc
{
    uint32_t width = 1280;
    uint32_t height = 720;

    Format format = Format::BGRA8_UNORM;
    PresentMode present_mode = PresentMode::Immediate;

    uint32_t image_count = 3;
};

class Swapchain
{
  public:
    explicit Swapchain(const PhysicalDevice& physical_device, const Device& device, const Surface& surface,
                       const SwapchainDesc& desc);

    ~Swapchain();

    Swapchain(const Swapchain&) = delete;
    Swapchain& operator=(const Swapchain&) = delete;

    Swapchain(Swapchain&&) noexcept = delete;
    Swapchain& operator=(Swapchain&&) noexcept = delete;

    AcquireResult acquire_next_image(Semaphore& signal_semaphore);
    void recreate(uint32_t width, uint32_t height);

    [[nodiscard]] bool supports_readback() const { return m_supports_readback; }

    [[nodiscard]] Format format() const { return m_desc.format; }

    [[nodiscard]] uint32_t width() const { return m_desc.width; }

    [[nodiscard]] uint32_t height() const { return m_desc.height; }

    [[nodiscard]] uint32_t image_count() const { return static_cast<uint32_t>(m_image_views.size()); }

    [[nodiscard]] Image& image(uint32_t index)
    {
        if (index >= m_image_views.size())
        {
            throw std::out_of_range("Swapchain image index out of range.");
        }

        return m_images[index];
    }

    [[nodiscard]] const Image& image(uint32_t index) const
    {
        if (index >= m_image_views.size())
        {
            throw std::out_of_range("Swapchain image index out of range.");
        }

        return m_images[index];
    }

    [[nodiscard]] ImageView& image_view(uint32_t index)
    {
        if (index >= m_image_views.size())
        {
            throw std::out_of_range("Swapchain image view index out of range.");
        }

        return m_image_views[index];
    }

    [[nodiscard]] const ImageView& image_view(uint32_t index) const
    {
        if (index >= m_image_views.size())
        {
            throw std::out_of_range("Swapchain image view index out of range.");
        }

        return m_image_views[index];
    }

  private:
    friend class vulkan::VulkanAccess;

    void create();

    std::vector<Image> m_images;
    std::vector<ImageView> m_image_views;

    const PhysicalDevice& m_physical_device;
    const Device& m_device;
    SwapchainDesc m_desc;
    bool m_supports_readback = false;

    struct Impl;
    std::unique_ptr<Impl> m_impl;
};

} // namespace ogfx

#endif // OGFX_SWAPCHAIN_HPP
