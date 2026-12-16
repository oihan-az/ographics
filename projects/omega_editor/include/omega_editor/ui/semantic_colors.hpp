#ifndef OMEGA_EDITOR_SEMANTIC_COLORS_HPP
#define OMEGA_EDITOR_SEMANTIC_COLORS_HPP

#include <imgui.h>

namespace omega_editor::semantic_colors
{

inline constexpr ImVec4 success{0.45f, 0.75f, 0.55f, 1.0f};

inline constexpr ImVec4 information{0.45f, 0.60f, 0.85f, 1.0f};

inline constexpr ImVec4 warning{0.95f, 0.62f, 0.30f, 1.0f};

inline constexpr ImVec4 error{0.90f, 0.35f, 0.35f, 1.0f};

inline constexpr ImVec4 pending{0.70f, 0.62f, 0.88f, 1.0f};

} // namespace omega_editor::semantic_colors

#endif // OMEGA_EDITOR_SEMANTIC_COLORS_HPP
