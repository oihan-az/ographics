#ifndef OMEGA_MATERIAL_RENDERABLE_HPP
#define OMEGA_MATERIAL_RENDERABLE_HPP

#include <omega_graphics/renderable/renderable.hpp>
#include <omega_graphics/material/material_handle.hpp>

#include <type_traits>

namespace omega
{

template <typename T, typename TBase = Renderable> struct MaterialRenderable : public TBase
{
    static_assert(std::is_base_of_v<Renderable, TBase>);

    MaterialHandle<T> material{};
};

} // namespace omega

#endif // OMEGA_MATERIAL_RENDERABLE_HPP
