#ifndef OMEGA_IMPORTING_ASSET_FILE_IMPORTER_TPP
#define OMEGA_IMPORTING_ASSET_FILE_IMPORTER_TPP

#include <stdexcept>
#include <memory>
#include <type_traits>
#include <utility>

namespace omega::importing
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
                         [cleanup = std::forward<TCleanup>(cleanup)](ErasedHandle id) mutable
                         {
                             std::invoke(cleanup, THandle{id.index, id.generation});
                         }});

    try
    {
        const auto handle = std::invoke(std::forward<TFactory>(factory));
        const auto id = ErasedHandle::from<THandle>(handle);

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

    auto shared = std::make_shared<AssetFileImport<THandle>>(std::move(import));
    register_prepared_importer<THandle>(
        std::move(extensions), [](const std::filesystem::path& path) { return path; },
        [shared](AssetImportContext& context, const std::filesystem::path& path) { return (*shared)(context, path); });
}

template <typename THandle, typename TPrepare, typename TFinalize>
void AssetFileImporter::register_prepared_importer(std::vector<std::string> extensions, TPrepare prepare,
                                                   TFinalize finalize)
{
    register_entry(typeid(THandle),
                   {std::move(extensions),
                    [prepare = std::move(prepare), finalize = std::move(finalize)](const std::filesystem::path& path)
                    {
                        auto prepared = std::make_shared<std::invoke_result_t<TPrepare, const std::filesystem::path&>>(
                            std::invoke(prepare, path));
                        return PreparedAssetImport(
                            [prepared = std::move(prepared), finalize](AssetImportContext& context) mutable
                            {
                                const auto handles = std::invoke(finalize, context, std::move(*prepared));
                                std::vector<ErasedHandle> ids;
                                ids.reserve(handles.size());
                                for (const auto handle : handles)
                                    ids.push_back(ErasedHandle::from(handle));
                                return ids;
                            });
                    }});
}

} // namespace omega::importing

#endif // OMEGA_IMPORTING_ASSET_FILE_IMPORTER_TPP
