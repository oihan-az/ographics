#ifndef OMEGA_MATERIAL_EVENT_HPP
#define OMEGA_MATERIAL_EVENT_HPP

#include <omega/material/material_handle.hpp>

#include <cstdint>

namespace omega
{

enum class MaterialEventType : uint8_t
{
    Created,
    Modified,
    Destroyed
};

template <typename T> 
struct MaterialEvent
{
    MaterialEventType type;
    MaterialHandle<T> material;
};

} // namespace omega

#endif // OMEGA_MATERIAL_EVENT_HPP