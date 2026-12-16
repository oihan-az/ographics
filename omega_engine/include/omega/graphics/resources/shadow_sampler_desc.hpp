#ifndef OMEGA_SHADOW_SAMPLER_DESC_HPP
#define OMEGA_SHADOW_SAMPLER_DESC_HPP

#include <ogfx/sampler.hpp>

namespace omega
{

inline ogfx::SamplerDesc make_shadow_sampler_desc()
{
    ogfx::SamplerDesc desc{};

    desc.min_filter = ogfx::Filter::Linear;
    desc.mag_filter = ogfx::Filter::Linear;
    desc.mip_filter = ogfx::MipmapFilter::Linear;

    desc.address_u = ogfx::AddressMode::ClampToEdge;
    desc.address_v = ogfx::AddressMode::ClampToEdge;
    desc.address_w = ogfx::AddressMode::ClampToEdge;

    desc.compare_enable = true;
    desc.compare_op = ogfx::CompareOp::LessOrEqual;

    return desc;
}

inline ogfx::SamplerDesc make_shadow_depth_sampler_desc()
{
    ogfx::SamplerDesc desc = make_shadow_sampler_desc();

    desc.min_filter = ogfx::Filter::Nearest;
    desc.mag_filter = ogfx::Filter::Nearest;
    desc.compare_enable = false;

    return desc;
}

} // namespace omega

#endif // OMEGA_SHADOW_SAMPLER_DESC_HPP
