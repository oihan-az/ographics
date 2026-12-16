#ifndef OMEGA_EDITOR_COMPONENT_EDITOR_CONTEXT_HPP
#define OMEGA_EDITOR_COMPONENT_EDITOR_CONTEXT_HPP

#include <omega_editor/mesh_editor/mesh_editor_context.hpp>
#include <omega_editor/material_editor/material_editor_context.hpp>

namespace omega_editor
{

struct ComponentEditorContext
{
    MaterialEditorContext materials;

    MeshEditorContext meshes;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_COMPONENT_EDITOR_CONTEXT_HPP
