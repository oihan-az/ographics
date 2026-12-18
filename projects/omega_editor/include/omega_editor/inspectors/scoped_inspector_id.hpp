#ifndef OMEGA_EDITOR_SCOPED_INSPECTOR_ID_HPP
#define OMEGA_EDITOR_SCOPED_INSPECTOR_ID_HPP

#include <imgui.h>

namespace omega_editor
{

class ScopedInspectorId
{
  public:
    explicit ScopedInspectorId(const char* id) { ImGui::PushID(id); }
    explicit ScopedInspectorId(int id) { ImGui::PushID(id); }
    ~ScopedInspectorId() { ImGui::PopID(); }

    ScopedInspectorId(const ScopedInspectorId&) = delete;
    ScopedInspectorId& operator=(const ScopedInspectorId&) = delete;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_SCOPED_INSPECTOR_ID_HPP
