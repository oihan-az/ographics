#ifndef OMEGA_ASSET_FILE_IMPORTER_HPP
#define OMEGA_ASSET_FILE_IMPORTER_HPP

#include <omega/graphics/assets/core/asset_id.hpp>

#include <filesystem>
#include <functional>
#include <map>
#include <span>
#include <string>
#include <string_view>
#include <typeindex>
#include <vector>

namespace omega
{

class ProjectAssetSystem;

// Tracks newly created runtime assets until the entire source file is imported
// and, if a project is open, persisted. Cleanup is specific to the adapter
class AssetImportContext
{
  public:
    // The factory creates one fresh asset (or throws and cleans up its own
    // partial work). The cleanup callback must not throw
    template <typename THandle, typename TFactory, typename TCleanup>
    THandle create(TFactory&& factory, TCleanup&& cleanup);

  private:
    friend class AssetFileImporter;

    explicit AssetImportContext(ProjectAssetSystem* project_assets);
    ~AssetImportContext();
    AssetImportContext(const AssetImportContext&) = delete;
    AssetImportContext& operator=(const AssetImportContext&) = delete;

    struct Created
    {
        AssetId id;
        std::function<void(AssetId)> cleanup;
    };

    bool owns(AssetId id) const;
    bool is_registered(AssetId id) const;
    void commit(std::span<const AssetId> roots);

    ProjectAssetSystem* m_project_assets;
    std::vector<Created> m_created;
};

template <typename THandle>
using AssetFileImport = std::function<std::vector<THandle>(AssetImportContext&, const std::filesystem::path&)>;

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

    [[nodiscard]]
    std::vector<std::string> supported_extensions(std::type_index type) const;

    [[nodiscard]]
    bool supports(std::type_index type, const std::filesystem::path& path) const;

    std::vector<AssetId> import(std::type_index type, const std::filesystem::path& path);

  private:
    struct Entry
    {
        std::vector<std::string> extensions;
        AssetFileImport<AssetId> import;
    };

    void register_entry(std::type_index type, Entry entry);
    const Entry* find_entry(std::type_index type, std::string_view extension) const;

    ProjectAssetSystem* m_project_assets;
    std::map<std::type_index, std::vector<Entry>> m_entries;
};

} // namespace omega

#include <omega/assets/asset_file_importer.tpp>

#endif // OMEGA_ASSET_FILE_IMPORTER_HPP
