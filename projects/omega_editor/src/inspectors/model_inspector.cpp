#include <omega_editor/inspectors/model_inspector.hpp>

#include <omega_editor/assets/rendered_thumbnail_cache.hpp>
#include <omega_editor/ui/fonts.hpp>
#include <omega_editor/widgets/asset_browser.hpp>
#include <omega_editor/widgets/asset_thumbnail.hpp>
#include <omega_editor/widgets/inspector.hpp>

#include <omega/model/model_system.hpp>

#include <imgui.h>

#include <algorithm>
#include <optional>

namespace omega_editor
{

ModelInspector::ModelInspector(const omega::ModelSystem& models) : m_models(models) {}

void ModelInspector::set_thumbnail_cache(RenderedThumbnailCache& cache)
{
    m_thumbnails = &cache;
}

void ModelInspector::render(omega::ModelHandle handle)
{
    using namespace widgets;

    const auto* model = m_models.get(handle);

    if (!model)
    {
        ImGui::TextDisabled("Model unavailable.");

        return;
    }

    ImGui::PushID(this);

    ImGui::PushID(static_cast<int>(handle.index));

    ImGui::PushID(static_cast<int>(handle.generation));

    // Model identity
    {
        const fonts::ScopedFont font(fonts::semibold());

        if (model->name.empty())
            ImGui::Text("Model %u", handle.index);
        else
            ImGui::TextWrapped("%s", model->name.c_str());
    }

    ImGui::TextDisabled("Model asset");

    ImGui::Spacing();

    // Rendered preview
    ImGui::SeparatorText("Preview");

    {
        std::optional<ImTextureID> thumbnail;

        if (m_thumbnails)
        {
            thumbnail = m_thumbnails->get_thumbnail(asset_browser_key(handle), true);
        }

        const float available = ImGui::GetContentRegionAvail().x;

        const float size = std::clamp(available, 1.0f, 256.0f);

        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + std::max(0.0f, available - size) * 0.5f);

        ImGui::Dummy(ImVec2(size, size));

        if (ImGui::IsItemVisible())
        {
            draw_asset_thumbnail(*ImGui::GetWindowDrawList(),

                                 ImGui::GetItemRectMin(),

                                 ImGui::GetItemRectMax(),

                                 thumbnail,

                                 1.0f);
        }
    }

    ImGui::Spacing();

    // Model structure
    ImGui::SeparatorText("Structure");

    if (begin_properties("ModelStructure"))
    {
        property("Nodes");

        ImGui::Text("%zu", model->nodes.size());

        property("Root nodes");

        ImGui::Text("%zu", model->root_nodes.size());

        property("Meshes");

        ImGui::Text("%zu", model->meshes.size());

        property("Primitives");

        ImGui::Text("%zu", model->primitive_count());

        property("Asset references");

        ImGui::Text("%zu", model->references.size());

        ImGui::EndTable();
    }

    ImGui::Spacing();

    // Imported mesh definitions
    if (ImGui::TreeNodeEx("Meshes", section_flags))
    {
        for (size_t i = 0; i < model->meshes.size(); ++i)
        {
            const auto& mesh = model->meshes[i];

            ImGui::PushID(static_cast<int>(i));

            if (mesh.name.empty())
                ImGui::Text("Mesh %zu", i);
            else
                ImGui::TextUnformatted(mesh.name.c_str());

            ImGui::TextDisabled("%zu primitives", mesh.primitives.size());

            ImGui::PopID();
        }

        ImGui::TreePop();
    }

    ImGui::Spacing();

    // Registry identity
    if (ImGui::TreeNodeEx("Asset Identity", section_flags))
    {
        if (begin_properties("ModelIdentity"))
        {
            property("Index");

            ImGui::Text("%u", handle.index);

            property("Generation");

            ImGui::Text("%u", handle.generation);

            ImGui::EndTable();
        }

        ImGui::TreePop();
    }

    ImGui::Spacing();

    ImGui::TextDisabled("Drag into the scene hierarchy to instantiate.");

    ImGui::PopID();
    ImGui::PopID();
    ImGui::PopID();
}

} // namespace omega_editor
