#ifndef OMEGA_EDITOR_STATUS_BAR_HPP
#define OMEGA_EDITOR_STATUS_BAR_HPP

#include <omega_editor/layout/panel_slot.hpp>

#include <imgui.h>

#include <cstddef>
#include <cstdint>
#include <string>

namespace omega_editor
{

class SceneDocument;
class ComponentEditorRegistry;
class RenderFeatureEditorRegistry;

struct StatusBarData
{
    uint32_t entity_count = 0;

    std::string selected_object;

    ImVec2 viewport_size{0.0f, 0.0f};

    float fps = 0.0f;
    std::size_t console_warnings = 0;
    std::size_t console_errors = 0;
};

class StatusBar
{
  public:
    float height() const;

    void render(const PanelBounds& bounds, const StatusBarData& data, SceneDocument& document, bool input_blocked,
                const ComponentEditorRegistry& components, const RenderFeatureEditorRegistry& features) const;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_STATUS_BAR_HPP
