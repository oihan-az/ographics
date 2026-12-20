#include <omega_editor/inspectors/prefab_inspector.hpp>

#include <omega_editor/assets/rendered_thumbnail_cache.hpp>
#include <omega_editor/ui/fonts.hpp>
#include <omega_editor/widgets/asset_browser.hpp>
#include <omega_editor/widgets/asset_thumbnail.hpp>
#include <omega_editor/widgets/inspector.hpp>
#include <omega_editor/widgets/primary_button.hpp>
#include <omega_editor/widgets/icon_button.hpp>
#include <omega_editor/inspectors/entity_inspector.hpp>
#include <omega_editor/component_editor/component_editor_registry.hpp>
#include <omega/core/event/event_system.hpp>
#include <omega_ecs/entity/entity_system.hpp>
#include <omega_ecs/hierarchy/hierarchy_system.hpp>
#include <omega_scene/name/entity_name.hpp>
#include <omega_editor/scene/scene_document.hpp>

#include <omega_scene/prefab/prefab_system.hpp>
#include <omega_serialization/component/component_serialization_registry.hpp>
#include <omega_scene/name/name.hpp>
#include <omega/core/uuid.hpp>
#include <map>
#include <exception>

#include <imgui.h>

#include <algorithm>
#include <optional>

namespace omega_editor
{

struct PrefabInspector::Edit
{
    omega::PrefabHandle handle;
    omega::PrefabAsset original;

    omega::EventSystem events;
    omega::EntitySystem entities{events};
    omega::HierarchySystem hierarchy{events, entities};
    omega::ComponentSystem components{events, entities};
    SceneDocument document;
    EntityInspector inspector;
    omega::EntityHierarchyInstance instance;
    omega::Entity selected;
    std::string error;

    Edit(omega::PrefabHandle handle, const omega::PrefabAsset& source,
         const omega::ComponentSerializationRegistry& serializers, ComponentEditorRegistry& editors,
         const std::optional<ComponentEditorContext>& context)
        : handle(handle),
          original(source),
          document(entities, components, hierarchy, serializers),
          inspector(entities, components, document, editors)
    {
        omega::ComponentSerializationContext references{.read_asset = [&](const std::string& id)
                                                        {
                                                            return original.references.at(id);
                                                        }};
        instance = omega::EntityHierarchySerializer::instantiate(original.hierarchy, entities, components, hierarchy,
                                                                 serializers, references);
        selected = instance.roots.front();
        if (context)
        {
            auto draft_context = *context;
            draft_context.meshes.select_mesh = {};
            draft_context.materials.select_material = {};
            draft_context.materials.select_texture = {};
            inspector.set_context(std::move(draft_context));
        }
        update();
    }

    void update()
    {
        events.swap_all_buffers();
        entities.update();
        hierarchy.update();
        components.update();
        document.complete_scene_action();
    }

    omega::PrefabAsset capture(const omega::ComponentSerializationRegistry& serializers) const
    {
        omega::PrefabAsset result{.name = original.name};
        std::unordered_map<omega::ErasedHandle, std::string, omega::ErasedHandleHash> asset_ids;
        for (const auto& [id, handle] : original.references)
            asset_ids.emplace(handle, id);
        omega::ComponentSerializationContext references{
            .write_asset = [&](omega::ErasedHandle handle)
            {
                auto it = asset_ids.find(handle);
                if (it == asset_ids.end())
                    it = asset_ids.emplace(handle, omega::generate_uuid()).first;
                result.references.emplace(it->second, handle);
                return it->second;
            }};
        result.hierarchy = omega::EntityHierarchySerializer::capture(instance.entities, entities, components, hierarchy,
                                                                     serializers, references);
        return result;
    }
};

PrefabInspector::PrefabInspector(omega::PrefabSystem& prefabs, const omega::ComponentSerializationRegistry& serializers,
                                 SceneDocument& document, ComponentEditorRegistry& editors)
    : m_prefabs(prefabs), m_serializers(serializers), m_document(document), m_editors(editors)
{
}

PrefabInspector::~PrefabInspector() = default;

void PrefabInspector::set_context(ComponentEditorContext context)
{
    m_context.emplace(std::move(context));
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

    if (icon_text_button("Edit Prefab", icons::draw_prefab, ImVec2(-1, ImGui::GetFrameHeight())))
    {
        try
        {
            m_edit = std::make_unique<Edit>(handle, *prefab, m_serializers, m_editors, m_context);
            ImGui::OpenPopup("Prefab Editor");
            m_open_error.clear();
        }
        catch (const std::exception& error)
        {
            m_open_error = error.what();
        }
    }
    if (!m_open_error.empty())
        ImGui::TextWrapped("%s", m_open_error.c_str());
    render_editor();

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

void PrefabInspector::render_editor()
{
    if (!m_edit)
        return;

    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(ImVec2(820, 540), ImGuiCond_FirstUseEver);
    bool open = true;
    if (!ImGui::BeginPopupModal("Prefab Editor", &open))
    {
        m_edit.reset();
        return;
    }

    auto& edit = *m_edit;
    const auto& io = ImGui::GetIO();
    if (io.KeyCtrl && !io.WantTextInput)
    {
        if (ImGui::IsKeyPressed(ImGuiKey_Z, false))
            edit.document.request_history(io.KeyShift);
        else if (ImGui::IsKeyPressed(ImGuiKey_Y, false))
            edit.document.request_history(true);
    }
    const float footer = ImGui::GetFrameHeightWithSpacing();
    ImGui::BeginChild("Hierarchy", ImVec2(ImGui::GetContentRegionAvail().x * 0.31f, -footer), ImGuiChildFlags_Borders);
    ImGui::SeparatorText("Hierarchy");
    const auto draw_node = [&](auto&& self, omega::Entity entity) -> void
    {
        const auto& id = edit.instance.entities.at(entity);
        const auto& children = edit.hierarchy.get_children(entity);
        const auto name = omega::entity_display_name(entity, edit.components);
        ImGuiTreeNodeFlags flags =
            ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_SpanAvailWidth | ImGuiTreeNodeFlags_DefaultOpen;
        if (children.empty())
            flags |= ImGuiTreeNodeFlags_Leaf;
        if (edit.selected == entity)
            flags |= ImGuiTreeNodeFlags_Selected;
        const bool expanded = ImGui::TreeNodeEx(id.c_str(), flags, "%s", name.c_str());
        if (ImGui::IsItemClicked() && !ImGui::IsItemToggledOpen() && entity != edit.selected)
        {
            edit.inspector.reset();
            edit.selected = entity;
        }
        if (expanded)
        {
            for (const auto child : children)
                self(self, child);
            ImGui::TreePop();
        }
    };
    for (const auto root : edit.instance.roots)
        draw_node(draw_node, root);
    ImGui::EndChild();

    ImGui::SameLine();
    ImGui::BeginChild("Inspector", ImVec2(0, -footer), ImGuiChildFlags_Borders);
    ImGui::SeparatorText("Inspector");
    edit.inspector.render(edit.selected);
    edit.document.end_transform_frame();
    if (!edit.error.empty())
        ImGui::TextWrapped("%s", edit.error.c_str());
    ImGui::EndChild();

    try
    {
        edit.document.replay_requested_history();
        edit.update();
        if (widgets::primary_button("Apply", ImVec2(100, 0)))
        {
            auto draft = edit.capture(m_serializers);
            if (draft.hierarchy != edit.original.hierarchy || draft.references != edit.original.references)
            {
                auto replay = [&prefabs = m_prefabs, handle = edit.handle, before = edit.original,
                               after = std::move(draft)](bool forward)
                {
                    return prefabs.set_content(handle, forward ? before : after, forward ? after : before);
                };
                if (!replay(true))
                    throw std::runtime_error("The prefab changed while the editor was open");
                m_document.record_applied_edit("Edit Prefab", std::move(replay), SceneDocument::HistoryIcon::Prefab,
                                               SceneDocument::HistoryScope::Asset, 0);
            }
            ImGui::CloseCurrentPopup();
            open = false;
        }
    }
    catch (const std::exception& error)
    {
        edit.error = error.what();
    }

    ImGui::SameLine();
    if (ImGui::Button("Cancel", ImVec2(100, 0)))
    {
        ImGui::CloseCurrentPopup();
        open = false;
    }
    ImGui::EndPopup();
    if (!open)
        m_edit.reset();
}

} // namespace omega_editor
