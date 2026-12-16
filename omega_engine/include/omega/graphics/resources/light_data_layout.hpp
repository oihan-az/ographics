#ifndef OMEGA_LIGHT_DATA_LAYOUT_HPP
#define OMEGA_LIGHT_DATA_LAYOUT_HPP

#include <orendergraph/resource_descriptors.hpp>

namespace omega
{

inline ogfx::ResourceSetLayoutDesc make_light_data_layout()
{
    ogfx::ResourceSetLayoutDesc layout{};

    for (uint32_t binding = 0; binding < 3; ++binding)
    {
        ogfx::ResourceBindingDesc desc{};
        desc.binding = binding;
        desc.type = ogfx::ResourceType::StorageBuffer;
        desc.stages = ogfx::ShaderStageFlags::Fragment | ogfx::ShaderStageFlags::Compute;

        layout.bindings.push_back(desc);
    }

    return layout;
}

} // namespace omega

#endif // OMEGA_LIGHT_DATA_LAYOUT_HPP
