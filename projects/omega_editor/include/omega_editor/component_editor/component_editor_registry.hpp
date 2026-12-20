#ifndef OMEGA_EDITOR_COMPONENT_EDITOR_REGISTRY_HPP
#define OMEGA_EDITOR_COMPONENT_EDITOR_REGISTRY_HPP

#include <omega_editor/component_editor/component_editor.hpp>

#include <functional>
#include <vector>

namespace omega_editor
{

class ComponentEditorRegistry
{
  public:
    template <typename T>
    void register_component(std::string name, std::function<bool(T&)> draw, icons::DrawIcon icon = nullptr,
                            int icon_priority = 0, bool copy_for_undo = false);
    template <typename T>
    void register_component(std::string name, std::function<bool(T&, ComponentEditorContext&)> draw,
                            icons::DrawIcon icon = nullptr, int icon_priority = 0, bool copy_for_undo = false);

    std::vector<ComponentEditor>& editors();
    const std::vector<ComponentEditor>& editors() const;

  private:
    std::vector<ComponentEditor> m_editors;

    template <typename T>
    void register_component_impl(std::string name, std::function<bool(T&, ComponentEditorContext*)> draw,
                                 icons::DrawIcon icon, int icon_priority, bool copy_for_undo);
};

} // namespace omega_editor

#include "component_editor_registry.tpp"

#endif // OMEGA_EDITOR_COMPONENT_EDITOR_REGISTRY_HPP
