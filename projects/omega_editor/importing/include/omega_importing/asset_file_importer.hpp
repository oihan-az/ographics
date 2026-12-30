#ifndef OMEGA_IMPORTING_ASSET_FILE_IMPORTER_HPP
#define OMEGA_IMPORTING_ASSET_FILE_IMPORTER_HPP

#include <omega/core/erased_handle.hpp>

#include <any>
#include <type_traits>
#include <filesystem>
#include <functional>
#include <map>
#include <span>
#include <string>
#include <string_view>
#include <typeindex>
#include <vector>
#include <utility>

namespace omega
{
class ProjectAssetSystem;
} // namespace omega

namespace omega::importing
{

// Tracks newly created runtime assets until the entire source file is imported
// and, if a project is open, persisted. Cleanup is specific to the adapter
class AssetImportContext
{
  public:
    // The factory creates one fresh asset (or throws and cleans up its own
    // partial work). The cleanup callback must not throw
    template <typename THandle, typename TFactory, typename TCleanup>
    THandle create(TFactory&& factory, TCleanup&& cleanup);

    bool owns(ErasedHandle id) const;

  private:
    friend class AssetFileImporter;

    explicit AssetImportContext(ProjectAssetSystem* project_assets);
    ~AssetImportContext();
    AssetImportContext(const AssetImportContext&) = delete;
    AssetImportContext& operator=(const AssetImportContext&) = delete;

    struct Created
    {
        ErasedHandle id;
        std::function<void(ErasedHandle)> cleanup;
    };

    bool is_registered(ErasedHandle id) const;
    std::vector<ErasedHandle> commit(std::span<const ErasedHandle> roots, std::string source_key);

    ProjectAssetSystem* m_project_assets;
    std::vector<Created> m_created;
};

template <typename THandle>
using AssetFileImport = std::function<std::vector<THandle>(AssetImportContext&, const std::filesystem::path&)>;

class AssetFileImporter;

class PreparedAssetImport
{
  public:
    PreparedAssetImport(PreparedAssetImport&&) = default;
    PreparedAssetImport& operator=(PreparedAssetImport&&) = default;

  private:
    friend class AssetFileImporter;
    using Finalize = std::function<std::vector<ErasedHandle>(AssetImportContext&)>;
    explicit PreparedAssetImport(Finalize finalize) : m_finalize(std::move(finalize)) {}

    Finalize m_finalize;
    const AssetFileImporter* m_owner = nullptr;
};

class AssetFileImporter
{
  public:
    explicit AssetFileImporter(ProjectAssetSystem* project_assets = nullptr);

    AssetFileImporter(const AssetFileImporter&) = delete;
    AssetFileImporter& operator=(const AssetFileImporter&) = delete;

    // The intended runtime handle type and file extension jointly identify the
    // adapter. Different asset types may support the same extension
    template <typename THandle>
    void register_importer(std::vector<std::string> extensions, AssetFileImport<THandle> import);

    template <typename THandle, typename TPrepare, typename TFinalize>
    void register_prepared_importer(std::vector<std::string> extensions, TPrepare prepare, TFinalize finalize);

    void set_import_history(std::function<void(std::span<const ErasedHandle>)> record);
    PreparedAssetImport prepare(std::type_index type, const std::filesystem::path& path,
                                const std::any& options = {}) const;
    std::vector<ErasedHandle> commit(PreparedAssetImport prepared, std::string source_key = {});

    [[nodiscard]]
    std::vector<std::string> supported_extensions(std::type_index type) const;

    [[nodiscard]]
    bool supports(std::type_index type, const std::filesystem::path& path) const;

    std::vector<ErasedHandle> import(std::type_index type, const std::filesystem::path& path);

  private:
    struct Entry
    {
        std::vector<std::string> extensions;
        std::function<PreparedAssetImport(const std::filesystem::path&, const std::any&)> prepare;
    };

    void register_entry(std::type_index type, Entry entry);
    const Entry* find_entry(std::type_index type, std::string_view extension) const;

    ProjectAssetSystem* m_project_assets;
    std::map<std::type_index, std::vector<Entry>> m_entries;
    std::function<void(std::span<const ErasedHandle>)> m_record_import;
};

} // namespace omega::importing

#include <omega_importing/asset_file_importer.tpp>

#endif // OMEGA_IMPORTING_ASSET_FILE_IMPORTER_HPP
