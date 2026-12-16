#ifndef OMEGA_SHADOW_DATA_LAYOUT_HPP
#define OMEGA_SHADOW_DATA_LAYOUT_HPP

#include <orendergraph/resource_descriptors.hpp>

namespace omega
{

inline ogfx::ResourceSetLayoutDesc make_shadow_data_layout()
{
    ogfx::ResourceSetLayoutDesc layout{};

    constexpr auto stages = ogfx::ShaderStageFlags::Fragment | ogfx::ShaderStageFlags::Compute;

    for (uint32_t binding = 0; binding <= 8; ++binding)
    {
        ogfx::ResourceBindingDesc desc{};
        desc.binding = binding;
        desc.type = (binding == 6 || binding == 7) ? ogfx::ResourceType::Sampler : ogfx::ResourceType::StorageBuffer;

        desc.stages = stages;

        layout.bindings.push_back(desc);
    }

    return layout;
}

inline ogfx::ResourceSetLayoutDesc make_shadow_atlas_layout(uint32_t max_atlas_descriptors)
{
    ogfx::ResourceSetLayoutDesc layout{};

    ogfx::ResourceBindingDesc pages{};
    pages.binding = 0;
    pages.type = ogfx::ResourceType::SampledTexture;
    pages.array_count = max_atlas_descriptors;
    pages.stages = ogfx::ShaderStageFlags::Fragment | ogfx::ShaderStageFlags::Compute;

    layout.bindings.push_back(pages);

    return layout;
}

} // namespace omega

#endif // OMEGA_SHADOW_DATA_LAYOUT_HPP
