#ifndef OMEGA_EDITOR_RENDER_FEATURE_EDITOR_REGISTRY_TPP
#define OMEGA_EDITOR_RENDER_FEATURE_EDITOR_REGISTRY_TPP

#include <orenderer/render_feature.hpp>

#include <algorithm>
#include <type_traits>
#include <utility>

namespace omega_editor
{

template <typename T>
void RenderFeatureEditorRegistry::register_feature(std::string name, std::function<void(T&)> draw, icons::DrawIcon icon)
{
    static_assert(std::is_base_of_v<orenderer::IRenderFeature, T>);

    RenderFeatureEditor editor;

    editor.type = std::type_index(typeid(T));
    editor.name = std::move(name);
    editor.icon = icon;

    editor.draw = [draw = std::move(draw)](orenderer::IRenderFeature& feature)
    {
        if (auto* typed_feature = dynamic_cast<T*>(&feature))
            draw(*typed_feature);
    };

    auto it = std::find_if(m_editors.begin(), m_editors.end(),
                           [&](const RenderFeatureEditor& current) { return current.type == editor.type; });

    if (it != m_editors.end())
        *it = std::move(editor);
    else
        m_editors.push_back(std::move(editor));
}

} // namespace omega_editor

#endif // OMEGA_EDITOR_RENDER_FEATURE_EDITOR_REGISTRY_TPP
