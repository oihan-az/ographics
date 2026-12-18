#ifndef OMEGA_RENDER_ITEM_HPP
#define OMEGA_RENDER_ITEM_HPP

#include <omega/core/math/matrix4.hpp>
#include <omega_graphics/material/material_handle.hpp>
#include <omega_graphics/mesh/mesh_handle.hpp>

namespace omega
{

template <typename T> struct RenderItem
{
    MeshHandle mesh;
    MaterialHandle<T> material;

    Matrix4 model{1.0f};
};

} // namespace omega

#endif // OMEGA_RENDER_ITEM_HPP
