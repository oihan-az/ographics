#include <omega_editor/render_feature_editor/render_feature_editor_registry.hpp>

namespace omega_editor
{

const RenderFeatureEditor* RenderFeatureEditorRegistry::find(std::type_index type) const
{
    for (const RenderFeatureEditor& editor : m_editors)
    {
        if (editor.type == type)
            return &editor;
    }

    return nullptr;
}

std::vector<RenderFeatureEditor>& RenderFeatureEditorRegistry::editors()
{
    return m_editors;
}

const std::vector<RenderFeatureEditor>& RenderFeatureEditorRegistry::editors() const
{
    return m_editors;
}

} // namespace omega_editor
