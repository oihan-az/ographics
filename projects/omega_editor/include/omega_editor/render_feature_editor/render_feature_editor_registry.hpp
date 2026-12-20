#ifndef OMEGA_EDITOR_RENDER_FEATURE_EDITOR_REGISTRY_HPP
#define OMEGA_EDITOR_RENDER_FEATURE_EDITOR_REGISTRY_HPP

#include <omega_editor/render_feature_editor/render_feature_editor.hpp>

#include <functional>
#include <vector>

namespace omega_editor
{

class RenderFeatureEditorRegistry
{
  public:
    template <typename T>
    void register_feature(std::string name, std::function<void(T&)> draw, icons::DrawIcon icon = nullptr);

    template <typename T, typename Draw, typename Read, typename Apply>
    void register_configurable_feature(std::string name, Draw draw, Read read, Apply apply, icons::DrawIcon icon);

    const RenderFeatureEditor* find(std::type_index type) const;

    std::vector<RenderFeatureEditor>& editors();

    const std::vector<RenderFeatureEditor>& editors() const;

  private:
    std::vector<RenderFeatureEditor> m_editors;
};

} // namespace omega_editor

#include "render_feature_editor_registry.tpp"

#endif // OMEGA_EDITOR_RENDER_FEATURE_EDITOR_REGISTRY_HPP
