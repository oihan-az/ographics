#include <omega_editor/inspectors/prefab_inspector.hpp>

#include <omega_editor/assets/rendered_thumbnail_cache.hpp>
#include <omega_editor/ui/fonts.hpp>
#include <omega_editor/widgets/asset_browser.hpp>
#include <omega_editor/widgets/asset_thumbnail.hpp>
#include <omega_editor/widgets/inspector.hpp>

#include <omega_scene/prefab/prefab_system.hpp>
#include <omega_serialization/component/component_serialization_registry.hpp>
#include <omega_scene/name/name.hpp>
#include <map>
#include <exception>

#include <imgui.h>

#include <algorithm>
#include <optional>

namespace omega_editor
{

PrefabInspector::PrefabInspector(const omega::PrefabSystem& prefabs,
                                 const omega::ComponentSerializationRegistry& serializers)
    : m_prefabs(prefabs), m_serializers(serializers)
{
}

void PrefabInspector::set_thumbnail_cache(RenderedThumbnailCache& cache)
{
    m_thumbnails = &cache;
}

void PrefabInspector::render(omega::PrefabHandle handle)
{
    using namespace widgets;

    const auto* prefab = m_prefabs.get(handle);

    if (!prefab)
    {
        ImGui::TextDisabled("Prefab unavailable");

        return;
    }

    ImGui::PushID(this);

    ImGui::PushID(static_cast<int>(handle.index));

    ImGui::PushID(static_cast<int>(handle.generation));

    // Prefab identity
    {
        const fonts::ScopedFont font(fonts::semibold());

        if (prefab->name.empty())
            ImGui::Text("Prefab %u", handle.index);
        else
            ImGui::TextWrapped("%s", prefab->name.c_str());
    }

    ImGui::TextDisabled("Prefab asset");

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

    ImGui::SeparatorText("Structure");
    if (begin_properties("PrefabStructure"))
    {
        property("Entities");
        ImGui::Text("%zu", prefab->hierarchy.entities.size());
        property("Asset references");
        ImGui::Text("%zu", prefab->references.size());
        ImGui::EndTable();
    }

    if (ImGui::TreeNodeEx("Entities", section_flags))
    {
        using Entry = omega::EntityHierarchyEntry;
        std::map<std::optional<std::string>, std::vector<const Entry*>> children;
        for (const auto& entity : prefab->hierarchy.entities)
            children[entity.parent].push_back(&entity);

        const auto render_entity = [&](auto&& self, const Entry& entity) -> void
        {
            std::string name = "Entity";
            try
            {
                if (const auto value = m_serializers.decode_component<omega::Name>(entity.components);
                    value && !value->value.empty())
                    name = value->value;
            }
            catch (const std::exception&)
            {
                // A malformed name must not prevent inspection
            }

            ImGui::PushID(entity.id.c_str());
            if (ImGui::TreeNodeEx("entity", section_flags, "%s", name.c_str()))
            {
                for (const auto& [component_name, component] : entity.components)
                    ImGui::TextDisabled("%s", component_name.c_str());

                if (const auto it = children.find(entity.id); it != children.end())
                    for (const auto* child : it->second)
                        self(self, *child);
                ImGui::TreePop();
            }
            ImGui::PopID();
        };

        if (const auto roots = children.find(std::nullopt); roots != children.end())
            for (const auto* entity : roots->second)
                render_entity(render_entity, *entity);
        ImGui::TreePop();
    }

    ImGui::TextDisabled("Drag into the scene hierarchy to instantiate");
    ImGui::PopID();
    ImGui::PopID();
    ImGui::PopID();
}

} // namespace omega_editor
