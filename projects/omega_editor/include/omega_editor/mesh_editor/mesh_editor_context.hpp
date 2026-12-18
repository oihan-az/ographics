#ifndef OMEGA_EDITOR_MESH_EDITOR_CONTEXT_HPP
#define OMEGA_EDITOR_MESH_EDITOR_CONTEXT_HPP

#include <omega_graphics/mesh/mesh_handle.hpp>

#include <imgui.h>

#include <functional>
#include <optional>

namespace omega
{

class GraphicsAssetSystem;

} // namespace omega

namespace omega_editor
{

struct MeshEditorContext
{
    const omega::GraphicsAssetSystem& assets;

    std::function<std::optional<ImTextureID>(omega::MeshHandle)> mesh_thumbnail;

    std::function<void(omega::MeshHandle)> select_mesh;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_MESH_EDITOR_CONTEXT_HPP
