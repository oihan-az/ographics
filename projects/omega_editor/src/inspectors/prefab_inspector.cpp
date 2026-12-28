#include <omega_editor/layout/action_icons.hpp>
#include <omega_editor/inspectors/prefab_inspector.hpp>

#include <omega_editor/assets/rendered_thumbnail_cache.hpp>
#include <omega_editor/rendering/preview_scene.hpp>
#include <omega_graphics/assets/graphics_asset_system.hpp>
#include "../rendering/viewport_renderables.hpp"
#include <limits>
#include <omega_editor/ui/fonts.hpp>
#include <omega_editor/widgets/asset_browser.hpp>
#include <omega_editor/widgets/asset_thumbnail.hpp>
#include <omega_editor/widgets/inspector.hpp>
#include <omega_editor/widgets/icon_button.hpp>
#include <omega/core/event/event_system.hpp>
#include <omega_ecs/entity/entity_system.hpp>
#include <omega_ecs/hierarchy/hierarchy_system.hpp>
#include <omega_scene/transform/transform_system.hpp>
#include <omega_graphics/camera/camera_system.hpp>
#include <omega_scene/transform/transform.hpp>
#include <omega/core/math/angle.hpp>
#include <utility>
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
    omega::TransformSystem transforms{events, components, hierarchy, entities};
    omega::CameraSystem cameras{events, components, hierarchy, entities, transforms};
    omega::EntityHierarchyInstance instance;
    omega::Entity camera;

    Edit(omega::PrefabHandle handle, const omega::PrefabAsset& source,
         const omega::ComponentSerializationRegistry& serializers, const omega::GraphicsAssetSystem& assets,
         PreviewEnvironment environment)
        : handle(handle), original(source), document(entities, components, hierarchy, serializers)
    {
        omega::ComponentSerializationContext references{.read_asset = [&](const std::string& id)
                                                        {
                                                            return original.references.at(id);
                                                        }};
        instance = omega::EntityHierarchySerializer::instantiate(original.hierarchy, entities, components, hierarchy,
                                                                 serializers, references);
        update();

        auto center = omega::Vector3(transforms.get_world_matrix(instance.roots.front())[3]);
        float radius = 3.0f;
        omega::MeshBounds bounds;
        bounds.minimum.fill(std::numeric_limits<float>::max());
        bounds.maximum.fill(std::numeric_limits<float>::lowest());
        bool fitted = false;
        for_each_viewport_renderable(entities, components,
                                     [&](omega::Entity entity, const omega::Renderable& renderable)
                                     {
                                         if (const auto* mesh = assets.metadata(renderable.mesh); mesh && mesh->bounds)
                                             fitted |= extend_preview_bounds(bounds, *mesh->bounds,
                                                                             transforms.get_world_matrix(entity));
                                     });
        if (fitted)
        {
            const omega::Vector3 minimum{bounds.minimum[0], bounds.minimum[1], bounds.minimum[2]};
            const omega::Vector3 maximum{bounds.maximum[0], bounds.maximum[1], bounds.maximum[2]};
            center = (minimum + maximum) * 0.5f;
            radius = std::max(0.25f, glm::length(maximum - minimum) * 0.5f);
        }
        const auto offset = omega::normalize(omega::Vector3{1.0f, 0.6f, 1.0f}) * radius * 2.5f;
        camera = entities.create_entity();
        components.add(camera, omega::Transform{.position = center + offset,
                                                .rotation = glm::quatLookAt(omega::normalize(-offset), {0, 1, 0})});
        omega::PerspectiveCamera perspective;
        perspective.proj.field_of_view = omega::radians(60.0f);
        perspective.proj.aspect_ratio = 16.0f / 9.0f;
        perspective.proj.near_plane = 0.05f;
        perspective.proj.far_plane = std::max(1000.0f, radius * 20.0f);
        components.add(camera, perspective);
        omega::OrthogonalCamera orthographic;
        orthographic.proj.left = -radius;
        orthographic.proj.right = radius;
        orthographic.proj.bottom = -radius;
        orthographic.proj.top = radius;
        orthographic.proj.near_plane = perspective.proj.near_plane;
        orthographic.proj.far_plane = perspective.proj.far_plane;
        components.add(camera, orthographic);
        document.exclude(camera);
        if (environment)
            document.exclude(environment(entities, components));
        update();
        document.mark_saved("Prefab");
    }

    void update()
    {
        document.replay_requested_history();
        events.swap_all_buffers();
        entities.update();
        transforms.prepare_hierarchy_changes();
        hierarchy.update();
        components.update();
        transforms.update();
        cameras.update();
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
                                 SceneDocument& document)
    : m_prefabs(prefabs), m_serializers(serializers), m_document(document)
{
}

PrefabInspector::~PrefabInspector() = default;

std::optional<omega::PrefabHandle> PrefabInspector::take_edit_request()
{
    return std::exchange(m_requested, std::nullopt);
}

void PrefabInspector::begin_edit(omega::PrefabHandle handle, const omega::GraphicsAssetSystem& assets,
                                 PreviewEnvironment environment)
{
    const auto* asset = m_prefabs.get(handle);
    if (!asset)
        throw std::invalid_argument("Prefab is unavailable");
    m_edit = std::make_unique<Edit>(handle, *asset, m_serializers, assets, environment);
}

void PrefabInspector::end_edit()
{
    m_edit.reset();
}

EditingWorld PrefabInspector::world() const
{
    auto& edit = *m_edit;
    return {edit.entities,   edit.components, edit.events,   edit.hierarchy,
            edit.transforms, edit.cameras,    edit.document, edit.camera};
}

omega::Entity PrefabInspector::root() const
{
    return m_edit->instance.roots.front();
}

std::string_view PrefabInspector::name() const
{
    return m_edit->original.name;
}

bool PrefabInspector::dirty() const
{
    return m_edit->document.is_dirty();
}

void PrefabInspector::update()
{
    m_edit->update();
}

void PrefabInspector::require_assets_unused(const omega::PersistentAssetRegistry& registry,
                                            std::span<const omega::PersistentAssetId> ids) const
{
    const auto* id = registry.find_id(omega::ErasedHandle::from(m_edit->handle));
    if (id && std::ranges::find(ids, *id) != ids.end())
        throw std::runtime_error("Prefab is open for editing");
    m_edit->document.require_assets_unused(registry, ids);
}

void PrefabInspector::apply()
{
    auto& edit = *m_edit;
    auto draft = edit.capture(m_serializers);
    if (draft.hierarchy != edit.original.hierarchy || draft.references != edit.original.references)
    {
        auto replay =
            [&prefabs = m_prefabs, handle = edit.handle, before = edit.original, after = std::move(draft)](bool forward)
        {
            return prefabs.set_content(handle, forward ? before : after, forward ? after : before);
        };
        if (!replay(true))
            throw std::runtime_error("The prefab changed while it was being edited");
        m_document.record_applied_edit("Edit Prefab", std::move(replay), SceneDocument::HistoryIcon::Prefab,
                                       SceneDocument::HistoryScope::Asset, 0);
        edit.original = *m_prefabs.get(edit.handle);
    }
    edit.document.mark_saved("Prefab");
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

    ImGui::BeginDisabled(is_editing());
    if (icon_text_button("Edit Prefab", icons::draw_prefab, ImVec2(-1, ImGui::GetFrameHeight())))
        m_requested = handle;
    ImGui::EndDisabled();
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
