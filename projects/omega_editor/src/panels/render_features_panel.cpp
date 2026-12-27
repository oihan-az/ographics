#include <omega_editor/layout/property_section.hpp>
#include <omega_editor/panels/render_features_panel.hpp>
#include <omega_editor/render_feature_editor/render_feature_editor_registry.hpp>
#include <omega_editor/ui/fonts.hpp>
#include <omega_editor/widgets/component_header.hpp>
#include <omega_editor/widgets/inspector.hpp>

#include <orenderer/render_pipeline.hpp>

#include <imgui.h>
#include <imgui_internal.h>
#include <omega_editor/scene/scene_document.hpp>

#include <cstddef>
#include <typeindex>

namespace omega_editor
{

RenderFeaturesPanel::RenderFeaturesPanel(RenderFeatureEditorRegistry& registry, SceneDocument& document)
    : m_registry(registry), m_document(document)
{
}

void RenderFeaturesPanel::set_pipeline(orenderer::RenderPipeline* pipeline)
{
    m_document.forget_pipeline_history();
    m_pipeline = pipeline;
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

    // Collect overview statistics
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
        const fonts::ScopedFont font(fonts::semibold());

        ImGui::TextUnformatted("Render Pipeline");
    }

    ImGui::Spacing();

    if (widgets::begin_overview("RenderPipelineOverview", 2))
    {
        widgets::overview_column(0, "Render Features");

        {
            const fonts::ScopedFont font(fonts::semibold());

            ImGui::Text("%zu", feature_count);
        }

        widgets::overview_column(1, "Configurable");

        {
            const fonts::ScopedFont font(fonts::semibold());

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
        const fonts::ScopedFont font(fonts::medium());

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
            const bool can_toggle = editor->is_enabled && editor->set_enabled;
            const bool was_enabled = can_toggle && editor->is_enabled(*feature);
            bool enabled = was_enabled;
            const auto header = widgets::component_header(editor->name.c_str(), editor->icon, false, false,
                                                          can_toggle ? &enabled : nullptr,
                                                          static_cast<bool>(editor->reset_configuration));
            if (header.reset_requested)
            {
                if (auto replay = editor->reset_configuration(*feature))
                {
                    m_document.record_applied_edit("Reset " + editor->name, std::move(replay),
                                                   SceneDocument::HistoryIcon::RenderFeature,
                                                   SceneDocument::HistoryScope::Pipeline, 0, editor->type);
                }
            }
            else if (enabled != was_enabled)
            {
                if (auto replay = editor->set_enabled(*feature, enabled))
                {
                    m_document.record_applied_edit((enabled ? "Enable " : "Disable ") + editor->name, std::move(replay),
                                                   SceneDocument::HistoryIcon::RenderFeature,
                                                   SceneDocument::HistoryScope::Pipeline, 0, editor->type);
                }
            }

            if (header.opened)
            {
                ImGui::Spacing();

                if (editor->edit_configuration)
                {
                    if (auto replay = editor->edit_configuration(*feature))
                    {
                        m_document.record_applied_edit(
                            "Edit " + editor->name, std::move(replay), SceneDocument::HistoryIcon::RenderFeature,
                            SceneDocument::HistoryScope::Pipeline, ImGui::GetActiveID(), editor->type);
                    }
                }
                else
                {
                    editor->draw(*feature);
                }
            }
        }

        end_property_section();

        ImGui::PopID();
    }

    ImGui::PopID();
    ImGui::PopID();
}

} // namespace omega_editor
