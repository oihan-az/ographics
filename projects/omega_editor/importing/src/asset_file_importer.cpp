#include <omega_importing/asset_file_importer.hpp>

#include <omega/core/filesystem/path.hpp>
#include <omega/project/assets/project_asset_system.hpp>

#include <algorithm>
#include <cctype>
#include <stdexcept>
#include <unordered_set>
#include <utility>

namespace omega::importing
{

namespace
{

std::string normalized_extension(std::string extension)
{
    std::transform(extension.begin(), extension.end(), extension.begin(),
                   [](unsigned char character) { return static_cast<char>(std::tolower(character)); });
    return extension;
}

} // namespace

AssetImportContext::AssetImportContext(ProjectAssetSystem* project_assets) : m_project_assets(project_assets) {}

AssetImportContext::~AssetImportContext()
{
    for (auto it = m_created.rbegin(); it != m_created.rend(); ++it)
        it->cleanup(it->id);
}

bool AssetImportContext::owns(ErasedHandle id) const
{
    return std::any_of(m_created.begin(), m_created.end(), [id](const Created& asset) { return asset.id == id; });
}

bool AssetImportContext::is_registered(ErasedHandle id) const
{
    return m_project_assets && m_project_assets->registry().find_id(id);
}

std::vector<ErasedHandle> AssetImportContext::commit(std::span<const ErasedHandle> roots, std::string source_key)
{
    if (!source_key.empty() && roots.size() != 1)
        throw std::invalid_argument("A source key requires exactly one root asset");

    if (roots.empty() && !m_created.empty())
        throw std::logic_error("The importer created assets but returned no import result");

    std::unordered_set<ErasedHandle, ErasedHandleHash> returned;
    for (const auto id : roots)
        if (!owns(id) || !returned.insert(id).second)
            throw std::logic_error("An import result must contain distinct assets created by the import context");

    std::vector<ErasedHandle> assets;
    if (m_project_assets && m_project_assets->is_open() && !m_created.empty())
    {
        assets.reserve(m_created.size());
        if (!source_key.empty())
            assets.push_back(roots.front());
        for (const auto& created : m_created)
            if (source_key.empty() || created.id != roots.front())
                assets.push_back(created.id);

        m_project_assets->persist(assets, std::move(source_key));
    }

    m_created.clear();
    return assets;
}

AssetFileImporter::AssetFileImporter(ProjectAssetSystem* project_assets) : m_project_assets(project_assets) {}

void AssetFileImporter::set_import_history(std::function<void(std::span<const ErasedHandle>)> record)
{
    m_record_import = std::move(record);
}

void AssetFileImporter::register_entry(std::type_index type, Entry entry)
{
    if (entry.extensions.empty())
        throw std::invalid_argument("An asset importer requires at least one file extension");

    std::unordered_set<std::string> extensions;
    for (auto& extension : entry.extensions)
    {
        extension = normalized_extension(std::move(extension));
        if (extension.size() < 2 || extension.front() != '.' ||
            extension.find_first_of("./\\ \t\r\n", 1) != std::string::npos || !extensions.insert(extension).second)
            throw std::invalid_argument("Invalid or duplicate import extension: " + extension);
    }

    for (const auto& extension : entry.extensions)
        if (find_entry(type, extension))
            throw std::invalid_argument("An importer is already registered for this asset type and extension: " +
                                        extension);

    m_entries[type].push_back(std::move(entry));
}

const AssetFileImporter::Entry* AssetFileImporter::find_entry(std::type_index type, std::string_view extension) const
{
    const auto entry = m_entries.find(type);
    if (entry == m_entries.end())
        return nullptr;

    for (const auto& adapter : entry->second)
        if (std::find(adapter.extensions.begin(), adapter.extensions.end(), extension) != adapter.extensions.end())
            return &adapter;

    return nullptr;
}

std::vector<std::string> AssetFileImporter::supported_extensions(std::type_index type) const
{
    std::vector<std::string> extensions;
    if (const auto entry = m_entries.find(type); entry != m_entries.end())
        for (const auto& adapter : entry->second)
            extensions.insert(extensions.end(), adapter.extensions.begin(), adapter.extensions.end());

    return extensions;
}

bool AssetFileImporter::supports(std::type_index type, const std::filesystem::path& path) const
{
    return find_entry(type, normalized_extension(path_to_utf8(path.extension()))) != nullptr;
}

PreparedAssetImport AssetFileImporter::prepare(std::type_index type, const std::filesystem::path& path,
                                               const std::any& options) const
{
    if (!m_entries.contains(type))
        throw std::invalid_argument("No file importer is registered for this asset type");

    std::error_code error;
    if (!std::filesystem::is_regular_file(path, error) || error)
        throw std::runtime_error("Path does not refer to a readable regular file");

    const auto extension = normalized_extension(path_to_utf8(path.extension()));
    const auto* entry = find_entry(type, extension);
    if (!entry)
        throw std::runtime_error("Unsupported file extension: " + extension);

    auto prepared = entry->prepare(path, options);
    prepared.m_owner = this;
    return prepared;
}

std::vector<ErasedHandle> AssetFileImporter::commit(PreparedAssetImport prepared, std::string source_key)
{
    if (!prepared.m_finalize || prepared.m_owner != this)
        throw std::invalid_argument("Invalid prepared import for this importer");

    AssetImportContext context(m_project_assets);
    auto result = prepared.m_finalize(context);
    auto created = context.commit(result, std::move(source_key));
    if (m_record_import && !created.empty())
        m_record_import(created);
    return result;
}

std::vector<ErasedHandle> AssetFileImporter::import(std::type_index type, const std::filesystem::path& path)
{
    return commit(prepare(type, path));
}

} // namespace omega::importing
