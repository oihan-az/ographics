#ifndef OGFX_FENCE_HPP
#define OGFX_FENCE_HPP

#include <memory>

namespace ogfx
{

namespace vulkan
{
class VulkanAccess;
} // namespace vulkan

class Device;

class Fence
{
  public:
    explicit Fence(const Device& device, bool signaled = false);
    ~Fence();

    Fence(const Fence&) = delete;
    Fence& operator=(const Fence&) = delete;

    Fence(Fence&&) noexcept;
    Fence& operator=(Fence&&) noexcept;

    [[nodiscard]] bool is_signaled() const;
    void wait();
    void reset();

  private:
    friend class vulkan::VulkanAccess;

    struct Impl;
    std::unique_ptr<Impl> m_impl;
};

} // namespace ogfx

#endif // OGFX_FENCE_HPP
