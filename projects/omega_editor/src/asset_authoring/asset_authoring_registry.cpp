#include <omega_editor/asset_authoring/asset_authoring_registry.hpp>

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace omega_editor
{

AssetAuthoringContext::AssetAuthoringContext(omega::ProjectAssetSystem& project,
                                             const omega::AssetSerializationRegistry& serializers)
    : m_project(project), m_serializers(serializers)
{
    if (!m_project.is_open())
        throw std::logic_error("No active project");
}

AssetAuthoringContext::~AssetAuthoringContext()
{
    // Dependents are created after their dependencies and destroyed first
    for (auto it = m_created.rbegin(); it != m_created.rend(); ++it)
    {
        const auto& serializer = m_serializers.require(it->type);
        serializer.reset(*it);
        serializer.destroy(*it);
    }
}

std::string AssetAuthoringContext::unique_name(std::string base) const
{
    if (base.find_first_not_of(" \t\r\n") == std::string::npos)
        throw std::invalid_argument("An authored asset requires a non-empty name");

    const auto& registry = m_project.registry();
    const auto used = [&](const std::string& name)
    {
        for (const auto& [id, desc] : registry.entries())
        {
            const auto handle = registry.find_handle(id);
            const auto state = handle ? m_serializers.require(desc.type).inspect(*handle) : std::nullopt;
            if ((state ? state->name : desc.name) == name)
                return true;
        }

        for (const auto handle : m_created)
            if (const auto state = m_serializers.require(handle.type).inspect(handle); state && state->name == name)
                return true;

        return false;
    };

    auto name = base;
    for (unsigned i = 2; used(name); ++i)
        name = base + " " + std::to_string(i);
    return name;
}

std::vector<omega::ErasedHandle> AssetAuthoringContext::commit(omega::ErasedHandle root)
{
    if (std::find(m_created.begin(), m_created.end(), root) == m_created.end())
        throw std::logic_error("The authored asset was not created through the authoring context");

    // Registration retains the complete batch transactionally and marks it pending
    m_project.register_assets(m_created);
    return std::exchange(m_created, {});
}

AssetAuthoringRegistry::AssetAuthoringRegistry(omega::ProjectAssetSystem& project,
                                               const omega::AssetSerializationRegistry& serializers)
    : m_project(project), m_serializers(serializers)
{
}

const std::map<std::type_index, AssetAuthoringEntry>& AssetAuthoringRegistry::entries() const
{
    return m_entries;
}

bool AssetAuthoringRegistry::is_open() const
{
    return m_project.is_open();
}

bool AssetAuthoringRegistry::can_edit(omega::ErasedHandle source) const
{
    return is_open() && m_project.registry().find_id(source) && m_serializers.require(source.type).inspect(source);
}

bool AssetAuthoringRegistry::can_duplicate(omega::ErasedHandle source) const
{
    const auto entry = m_entries.find(source.type);
    return entry != m_entries.end() && entry->second.duplicate && can_edit(source);
}

void AssetAuthoringRegistry::set_lifecycle_history(RecordLifecycle record)
{
    m_record_lifecycle = std::move(record);
}

void AssetAuthoringRegistry::set_scene_asset_use_check(omega::ProjectAssetSystem::CheckSceneUse check)
{
    m_check_scene_use = std::move(check);
}

const omega::ProjectAssetSystem::CheckSceneUse& AssetAuthoringRegistry::scene_asset_use_check() const
{
    return m_check_scene_use;
}

std::string AssetAuthoringRegistry::delete_block_reason(omega::ErasedHandle source) const
{
    const auto* id = m_project.registry().find_id(source);
    if (!id || !m_record_lifecycle)
        return "Only project assets can be deleted";

    try
    {
        m_project.require_removable(std::span{id, 1}, m_check_scene_use);
        return {};
    }
    catch (const std::exception& error)
    {
        return error.what();
    }
}

void AssetAuthoringRegistry::erase(omega::ErasedHandle source)
{
    if (!is_open() || !m_project.registry().find_id(source) || !m_record_lifecycle)
        throw std::invalid_argument("Only project assets can be deleted");
    m_record_lifecycle("Delete Asset", std::span{&source, 1}, false);
}

void AssetAuthoringRegistry::set_rename_history(std::function<void(std::function<bool(bool)>)> record)
{
    m_record_rename = std::move(record);
}

void AssetAuthoringRegistry::rename(omega::ErasedHandle source, std::string name)
{
    if (!can_edit(source))
        throw std::invalid_argument("Only project assets can be renamed");
    if (name.find_first_not_of(" \t\r\n") == std::string::npos)
        throw std::invalid_argument("A project asset requires a non-empty name");

    const auto id = *m_project.registry().find_id(source);
    const auto previous = m_serializers.require(source.type).inspect(source)->name;
    if (previous == name)
        return;

    m_project.rename(source, std::move(name));

    const auto actual_name = m_serializers.require(source.type).inspect(source)->name;
    if (!m_record_rename || previous == actual_name)
        return;

    m_record_rename(
        [&project = m_project, &serializers = m_serializers, id, previous, actual_name](bool forward)
        {
            const auto handle = project.registry().find_handle(id);
            if (!handle)
                return false;

            const auto state = serializers.require(handle->type).inspect(*handle);
            if (!state || state->name != (forward ? previous : actual_name))
                return false;

            project.rename(*handle, forward ? actual_name : previous);
            return true;
        });
}

omega::ErasedHandle AssetAuthoringRegistry::create(std::type_index type)
{
    const auto entry = m_entries.find(type);
    if (entry == m_entries.end() || !entry->second.create)
        throw std::invalid_argument("This asset type cannot be created");

    AssetAuthoringContext context(m_project, m_serializers);
    const auto root = entry->second.create(context);
    auto created = context.commit(root);
    if (m_record_lifecycle)
        m_record_lifecycle("Create Asset", created, true);
    return root;
}

omega::ErasedHandle AssetAuthoringRegistry::duplicate(omega::ErasedHandle source)
{
    if (!can_duplicate(source))
        throw std::invalid_argument("This asset cannot be duplicated");

    const auto state = m_serializers.require(source.type).inspect(source);
    if (!state)
        throw std::invalid_argument("Invalid source asset");

    AssetAuthoringContext context(m_project, m_serializers);
    const auto& entry = m_entries.at(source.type);
    const auto root = entry.duplicate(context, source, (state->name.empty() ? entry.name : state->name) + " Copy");
    auto created = context.commit(root);
    if (m_record_lifecycle)
        m_record_lifecycle("Duplicate Asset", created, true);
    return root;
}

} // namespace omega_editor
