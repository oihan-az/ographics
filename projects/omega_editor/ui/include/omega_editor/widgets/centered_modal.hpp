#ifndef OMEGA_EDITOR_CENTERED_MODAL_HPP
#define OMEGA_EDITOR_CENTERED_MODAL_HPP

#include <imgui.h>

#include <algorithm>

namespace omega_editor::widgets
{

inline bool begin_centered_modal(const char* label, ImVec2 size, bool* open = nullptr)
{
    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    constexpr float margin = 32.0f;

    size.x = std::min(size.x, std::max(1.0f, viewport->Size.x - margin));
    size.y = std::min(size.y, std::max(1.0f, viewport->Size.y - margin));

    const ImVec2 center = viewport->GetCenter();
    ImGui::SetNextWindowPos(ImVec2(center.x - size.x * 0.5f, center.y - size.y * 0.5f));
    ImGui::SetNextWindowSize(size, ImGuiCond_Always);

    constexpr auto flags = ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoSavedSettings;

    return ImGui::BeginPopupModal(label, open, flags);
}

} // namespace omega_editor::widgets

#endif // OMEGA_EDITOR_CENTERED_MODAL_HPP
