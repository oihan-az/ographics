#include <omega_editor/layout/property_section.hpp>
#include <omega_editor/panels/render_features_panel.hpp>
#include <omega_editor/render_feature_editor/render_feature_editor_registry.hpp>
#include <omega_editor/ui/fonts.hpp>
#include <omega_editor/widgets/component_header.hpp>
#include <omega_editor/widgets/inspector.hpp>

#include <orenderer/render_pipeline.hpp>

#include <imgui.h>

#include <cstddef>
#include <typeindex>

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
        ImGui::TextDisabled("No render pipeline assigned.");
        return;
    }

    ImGui::PushID(this);
    ImGui::PushID(m_pipeline);

    const auto& features = m_pipeline->features();

    std::size_t feature_count = 0;
    std::size_t editable_count = 0;

    // Collect overview statistics.
    for (const auto& feature : features)
    {
        if (!feature)
            continue;

        ++feature_count;

        if (m_registry.find(std::type_index(typeid(*feature))))
            ++editable_count;
    }

    // Pipeline overview
    {
        const Fonts::ScopedFont font(Fonts::semibold());

        ImGui::TextUnformatted("Render Pipeline");
    }

    ImGui::Spacing();

    if (widgets::begin_overview("RenderPipelineOverview", 2))
    {
        widgets::overview_column(0, "Render Features");

        {
            const Fonts::ScopedFont font(Fonts::semibold());

            ImGui::Text("%zu", feature_count);
        }

        widgets::overview_column(1, "Configurable");

        {
            const Fonts::ScopedFont font(Fonts::semibold());

            ImGui::Text("%zu", editable_count);
        }

        ImGui::EndTable();
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    if (editable_count == 0)
    {
        ImGui::TextDisabled(feature_count == 0 ? "No render features in this pipeline."
                                               : "No render feature editors available.");

        ImGui::PopID();
        ImGui::PopID();

        return;
    }

    // Render feature configuration
    {
        const Fonts::ScopedFont font(Fonts::medium());

        ImGui::TextDisabled("Feature Configuration");
    }

    ImGui::Spacing();

    for (const auto& feature : features)
    {
        if (!feature)
            continue;

        const auto* editor = m_registry.find(std::type_index(typeid(*feature)));

        if (!editor)
            continue;

        ImGui::PushID(feature.get());

        if (begin_property_section("RenderFeature"))
        {
            const auto header = widgets::component_header(editor->name.c_str(), editor->icon, false, false);

            if (header.opened)
            {
                ImGui::Spacing();

                editor->draw(*feature);
            }
        }

        end_property_section();

        ImGui::PopID();
    }

    ImGui::PopID();
    ImGui::PopID();
}

} // namespace omega_editor