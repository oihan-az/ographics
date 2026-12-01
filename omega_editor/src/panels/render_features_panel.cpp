#include <omega_editor/layout/property_section.hpp>
#include <omega_editor/panels/render_features_panel.hpp>
#include <omega_editor/render_feature_editor/render_feature_editor_registry.hpp>

#include <orenderer/render_pipeline.hpp>

#include <imgui.h>

namespace omega_editor
{

RenderFeaturesPanel::RenderFeaturesPanel(RenderFeatureEditorRegistry& registry) : m_registry(registry) {}

void RenderFeaturesPanel::set_pipeline(orenderer::RenderPipeline& pipeline)
{
    m_pipeline = &pipeline;
}

const char* RenderFeaturesPanel::title() const
{
    return "Rendering";
}

void RenderFeaturesPanel::render()
{
    if (!m_pipeline)
    {
        ImGui::TextDisabled("No render pipeline assigned");
        return;
    }

    bool found = false;

    for (const auto& feature : m_pipeline->features())
    {
        if (!feature)
            continue;

        const auto* editor = m_registry.find(std::type_index(typeid(*feature)));

        if (!editor)
            continue;

        found = true;

        ImGui::PushID(feature.get());

        if (begin_property_section("RenderFeature"))
        {
            if (ImGui::CollapsingHeader(editor->name.c_str(), ImGuiTreeNodeFlags_DefaultOpen))
            {
                ImGui::Spacing();

                editor->draw(*feature);
            }
        }

        end_property_section();

        ImGui::PopID();
    }

    if (!found)
        ImGui::TextDisabled("No render feature editors available");
}

} // namespace omega_editor