#ifndef OMEGA_LIGHT_DATA_PROVIDER_HPP
#define OMEGA_LIGHT_DATA_PROVIDER_HPP

#include <omega/graphics/resources/gpu_light_data.hpp>

#include <cstdint>

namespace ogfx
{

class ResourceSet;
struct ResourceSetLayoutDesc;

} // namespace ogfx

namespace omega
{

class ILightDataProvider
{
  public:
    virtual ~ILightDataProvider() = default;

    virtual const ogfx::ResourceSetLayoutDesc& resource_set_layout_desc() const = 0;
    virtual ogfx::ResourceSet* resource_set(uint32_t frame_index) const = 0;
    virtual GpuLightCounts light_counts(uint32_t frame_index) const = 0;
};

} // namespace omega

#endif // OMEGA_LIGHT_DATA_PROVIDER_HPP
