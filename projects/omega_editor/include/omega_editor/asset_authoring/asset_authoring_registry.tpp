#ifndef OMEGA_EDITOR_ASSET_AUTHORING_REGISTRY_TPP
#define OMEGA_EDITOR_ASSET_AUTHORING_REGISTRY_TPP

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace omega_editor
{

template <typename THandle, typename TFactory>
THandle AssetAuthoringContext::create(std::string base_name, TFactory&& factory)
{
    // Resolve cleanup and allocate tracking capacity before creating anything
    const auto& serializer = m_serializers.require(typeid(THandle));
    auto name = unique_name(std::move(base_name));
    m_created.reserve(m_created.size() + 1);

    const THandle handle = std::invoke(std::forward<TFactory>(factory), std::move(name));
    const auto id = omega::ErasedHandle::from(handle);

    if (m_project.registry().find_id(id) || std::find(m_created.begin(), m_created.end(), id) != m_created.end())
        throw std::logic_error("An authoring factory must return a newly created asset");

    m_created.push_back(id);
    if (!serializer.inspect(id))
        throw std::runtime_error("An authoring factory returned an invalid asset");

    return handle;
}

template <typename THandle, typename TFactory>
THandle AssetAuthoringRegistry::author(std::string base_name, TFactory&& factory)
{
    if (!is_open())
        throw std::logic_error("No open project");

    AssetAuthoringContext context(m_project, m_serializers);
    const auto handle = context.create<THandle>(std::move(base_name), std::forward<TFactory>(factory));
    auto created = context.commit(omega::ErasedHandle::from(handle));
    if (m_record_lifecycle)
        m_record_lifecycle("Create Asset", created, true);
    return handle;
}

template <typename THandle>
void AssetAuthoringRegistry::register_type(std::string name, AssetAuthoring<THandle> authoring)
{
    (void)m_serializers.require(typeid(THandle));

    if (name.empty() || (!authoring.create && !authoring.duplicate))
        throw std::invalid_argument("Invalid asset authoring registration");

    AssetAuthoringEntry entry;
    entry.name = std::move(name);

    if (authoring.create)
        entry.create = [create = std::move(authoring.create)](AssetAuthoringContext& context)
        {
            return omega::ErasedHandle::from(create(context));
        };

    if (authoring.duplicate)
        entry.duplicate = [duplicate = std::move(authoring.duplicate)](AssetAuthoringContext& context,
                                                                       omega::ErasedHandle source, std::string name)
        {
            if (source.type != typeid(THandle))
                throw std::invalid_argument("Incompatible asset authoring handle");
            return omega::ErasedHandle::from(
                duplicate(context, THandle{source.index, source.generation}, std::move(name)));
        };

    if (!m_entries.emplace(typeid(THandle), std::move(entry)).second)
        throw std::invalid_argument("Duplicate asset authoring registration");
}

} // namespace omega_editor

#endif // OMEGA_EDITOR_ASSET_AUTHORING_REGISTRY_TPP
