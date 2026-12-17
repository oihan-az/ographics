#ifndef OMEGA_ASSET_FILE_IMPORTER_TPP
#define OMEGA_ASSET_FILE_IMPORTER_TPP

#include <stdexcept>
#include <utility>

namespace omega
{

template <typename THandle, typename TFactory, typename TCleanup>
THandle AssetImportContext::create(TFactory&& factory, TCleanup&& cleanup)
{
    // A factory returns one asset; compound imports create their assets in
    // separate context operations so rollback order stays well-defined
    if (!m_created.empty() && m_created.back().id.type == typeid(void))
        throw std::logic_error("Import factories cannot create nested context assets");

    // Allocate rollback bookkeeping before invoking the factory
    m_created.push_back({{},
                         [cleanup = std::forward<TCleanup>(cleanup)](AssetId id) mutable
                         {
                             std::invoke(cleanup, THandle{id.index, id.generation});
                         }});

    try
    {
        const auto handle = std::invoke(std::forward<TFactory>(factory));
        const auto id = AssetId::from<THandle>(handle);

        if (owns(id) || is_registered(id))
            throw std::logic_error("An import factory must return a newly created asset");

        m_created.back().id = id;
        return handle;
    }
    catch (...)
    {
        // The current factory did not transfer ownership
        m_created.pop_back();
        throw;
    }
}

template <typename THandle>
void AssetFileImporter::register_importer(std::vector<std::string> extensions, AssetFileImport<THandle> import)
{
    if (!import)
        throw std::invalid_argument("An asset importer requires an import callback");

    register_entry(typeid(THandle),
                   {std::move(extensions),
                    [import = std::move(import)](AssetImportContext& context, const std::filesystem::path& path)
                    {
                        const auto handles = import(context, path);
                        std::vector<AssetId> ids;
                        ids.reserve(handles.size());
                        for (const auto handle : handles)
                            ids.push_back(AssetId::from(handle));
                        return ids;
                    }});
}

} // namespace omega

#endif // OMEGA_ASSET_FILE_IMPORTER_TPP
