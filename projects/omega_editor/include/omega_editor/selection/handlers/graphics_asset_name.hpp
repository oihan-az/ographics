#ifndef OMEGA_EDITOR_GRAPHICS_ASSET_NAME_HPP
#define OMEGA_EDITOR_GRAPHICS_ASSET_NAME_HPP

#include <omega_graphics/assets/graphics_asset_system.hpp>

#include <string>
#include <string_view>

namespace omega_editor
{

inline std::string graphics_asset_name(const omega::GraphicsAssetSystem& assets, omega::ErasedHandle id,
                                       std::string_view kind)
{
    const auto* info = assets.inspect(id);
    if (info && !info->options.name.empty())
        return info->options.name;

    return std::string(kind) + " " + std::to_string(id.index);
}

} // namespace omega_editor

#endif // OMEGA_EDITOR_GRAPHICS_ASSET_NAME_HPP
