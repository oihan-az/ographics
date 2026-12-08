#ifndef OMEGA_OPAQUE_RENDERABLE_HPP
#define OMEGA_OPAQUE_RENDERABLE_HPP

#include <omega/renderable/renderable.hpp>
#include <omega/texture/texture_handle.hpp>

#include <optional>

namespace omega
{

class MaterialSystem;

struct AlphaMaskProperties
{
    bool enabled = false;

    float cutoff = 0.5f;
    float factor = 1.0f;

    TextureHandle texture{};
};

struct OpaqueRenderable : public Renderable
{
    virtual ~OpaqueRenderable() = default;

    virtual std::optional<AlphaMaskProperties> alpha_mask_properties(MaterialSystem& materials) const = 0;
};

} // namespace omega

#endif // OMEGA_OPAQUE_RENDERABLE_HPP