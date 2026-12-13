#ifndef OMEGA_GRAPHICS_ASSET_SOURCE_HPP
#define OMEGA_GRAPHICS_ASSET_SOURCE_HPP

#include <functional>

namespace omega
{

template <typename T>
using AssetSource = std::function<T()>;

} // namespace omega

#endif OMEGA_GRAPHICS_ASSET_SOURCE_HPP
