#include <omega_editor/component_highlight/component_highlight_registry.hpp>
#include <omega_editor/component_highlight/register_component_highlights.hpp>

#include <omega_editor/component_highlight/highlights/camera_highlight.hpp>
#include <omega_editor/component_highlight/highlights/renderable_highlight.hpp>

#include <omega_graphics/camera/camera.hpp>

#include <omega_graphics/renderable/renderable.hpp>

namespace omega_editor
{

void register_component_highlights(ComponentHighlightRegistry& registry)
{

    registry.register_component<omega::PerspectiveCamera>(highlight_perspective_camera);

    registry.register_component<omega::OrthogonalCamera>(highlight_orthogonal_camera);

    registry.register_derived_component<omega::Renderable>(highlight_renderable);
}

} // namespace omega_editor
