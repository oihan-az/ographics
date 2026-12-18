#ifndef OMEGA_PREFAB_HANDLE_HPP
#define OMEGA_PREFAB_HANDLE_HPP

#include <omega/core/handle.hpp>

namespace omega
{

struct PrefabTag;
using PrefabHandle = Handle<PrefabTag>;
using PrefabHandleHash = HandleHash<PrefabTag>;

} // namespace omega

#endif // OMEGA_PREFAB_HANDLE_HPP
