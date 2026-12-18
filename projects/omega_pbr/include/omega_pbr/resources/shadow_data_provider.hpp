#ifndef OMEGA_SHADOW_DATA_PROVIDER_HPP
#define OMEGA_SHADOW_DATA_PROVIDER_HPP

#include <cstdint>

namespace ogfx
{

class ResourceSet;
struct ResourceSetLayoutDesc;

} // namespace ogfx

namespace omega
{

class IShadowDataProvider
{
  public:
    virtual ~IShadowDataProvider() = default;

    virtual const ogfx::ResourceSetLayoutDesc& shadow_data_layout_desc() const = 0;
    virtual const ogfx::ResourceSetLayoutDesc& atlas_layout_desc() const = 0;

    virtual ogfx::ResourceSet* shadow_data_set(uint32_t frame_index) const = 0;
    virtual ogfx::ResourceSet* atlas_set(uint32_t frame_index) const = 0;

    virtual uint32_t max_atlas_descriptors() const = 0;
};

} // namespace omega

#endif // OMEGA_SHADOW_DATA_PROVIDER_HPP
