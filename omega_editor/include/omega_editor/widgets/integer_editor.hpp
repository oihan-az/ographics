#ifndef OMEGA_EDITOR_INTEGER_EDITOR_HPP
#define OMEGA_EDITOR_INTEGER_EDITOR_HPP

#include <imgui.h>

#include <algorithm>
#include <cstdint>

namespace omega_editor::widgets
{

inline bool edit_count(const char* id, uint32_t& value, uint32_t minimum, uint32_t maximum, uint32_t step = 1,
                       uint32_t fast_step = 4)
{
    uint32_t updated = value;

    if (!ImGui::InputScalar(id, ImGuiDataType_U32, &updated, &step, &fast_step, "%u"))
    {
        return false;
    }

    updated = std::clamp(updated, minimum, maximum);

    if (updated == value)
        return false;

    value = updated;

    return true;
}

} // namespace omega_editor::widgets

#endif // OMEGA_EDITOR_INTEGER_EDITOR_HPP
