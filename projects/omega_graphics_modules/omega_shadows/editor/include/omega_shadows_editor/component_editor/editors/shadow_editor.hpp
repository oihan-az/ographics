#ifndef OMEGA_EDITOR_COMMON_SHADOW_EDITOR_HPP
#define OMEGA_EDITOR_COMMON_SHADOW_EDITOR_HPP

#include <cstdint>

namespace omega_editor
{

template <typename TShadow> bool edit_shadow(TShadow& shadow, uint32_t min_resolution, uint32_t max_resolution);

} // namespace omega_editor

#include "shadow_editor.tpp"

#endif // OMEGA_EDITOR_COMMON_SHADOW_EDITOR_HPP
