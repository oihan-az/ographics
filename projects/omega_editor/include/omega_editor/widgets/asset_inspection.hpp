#ifndef OMEGA_EDITOR_WIDGET_ASSET_INSPECTION_HPP
#define OMEGA_EDITOR_WIDGET_ASSET_INSPECTION_HPP

#include <omega/core/erased_handle.hpp>

namespace omega
{

class GraphicsAssetSystem;

} // namespace omega

namespace omega_editor::widgets
{

void inspect_asset(omega::GraphicsAssetSystem& assets, omega::ErasedHandle id, bool supports_gpu_residency = true);

} // namespace omega_editor::widgets

#endif // OMEGA_EDITOR_WIDGET_ASSET_INSPECTION_HPP
