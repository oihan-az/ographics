#include <omega/assets/asset_file_importer.hpp>

#include <omega/assets/mesh_importer.hpp>
#include <omega/core/filesystem/path.hpp>
#include <omega/assets/texture_loader.hpp>

#include <omega/graphics/assets/graphics_asset_system.hpp>

#include <omega/model/model_system.hpp>
#include <omega/project/assets/project_asset_system.hpp>

#include <algorithm>
#include <array>
#include <cctype>
#include <stdexcept>
#include <string>
#include <utility>

namespace omega
{

namespace
{

constexpr std::array<std::string_view, 9> texture_extensions{".png", ".jpg", ".jpeg", ".bmp", ".tga",
                                                             ".hdr", ".psd", ".pgm",  ".ppm"};

constexpr std::array<std::string_view, 7> mesh_extensions{".obj", ".fbx", ".gltf", ".glb", ".dae", ".ply", ".stl"};

constexpr std::array<std::string_view, 5> model_extensions{".obj", ".fbx", ".gltf", ".glb", ".dae"};

std::string normalized_extension(const std::filesystem::path& path)
{
    std::string extension = path_to_utf8(path.extension());

    std::transform(extension.begin(), extension.end(), extension.begin(),
                   [](unsigned char character) { return static_cast<char>(std::tolower(character)); });

    return extension;
}

} // namespace

AssetFileImporter::AssetFileImporter(GraphicsAssetSystem& assets, ModelSystem& models,
                                     ProjectAssetSystem* project_assets)
    : m_assets(assets), m_models(models), m_project_assets(project_assets)
{
}

std::span<const std::string_view> AssetFileImporter::supported_extensions(AssetFileType type)
{
    switch (type)
    {
    case AssetFileType::Texture:
        return texture_extensions;

    case AssetFileType::Mesh:
        return mesh_extensions;

    case AssetFileType::Model:
        return model_extensions;
    }

    return {};
}

bool AssetFileImporter::supports(AssetFileType type, const std::filesystem::path& path)
{
    const auto extension = normalized_extension(path);
    const auto supported = supported_extensions(type);
    return std::find(supported.begin(), supported.end(), std::string_view(extension)) != supported.end();
}

void AssetFileImporter::validate_file(AssetFileType type, const std::filesystem::path& path)
{
    std::error_code error;

    if (!std::filesystem::is_regular_file(path, error) || error)
    {
        throw std::runtime_error("Path does not refer to a readable regular file");
    }

    if (!supports(type, path))
    {
        throw std::runtime_error("Unsupported file extension: " + normalized_extension(path));
    }
}

TextureHandle AssetFileImporter::import_texture(const std::filesystem::path& path)
{
    validate_file(AssetFileType::Texture, path);

    TextureAsset texture;

    if (!TextureLoader::load(path, texture))
    {
        throw std::runtime_error("Failed to decode texture");
    }

    auto metadata = describe_texture(texture);
    auto source = m_store.store(texture);
    const auto handle = m_assets.create(std::move(metadata), std::move(source), {.name = path_to_utf8(path.stem())});
    try
    {
        if (m_project_assets && m_project_assets->is_open())
            m_project_assets->persist(AssetId::from(handle), m_models);
    }
    catch (...)
    {
        m_assets.destroy(handle);
        throw;
    }
    return handle;
}

std::vector<MeshHandle> AssetFileImporter::import_meshes(const std::filesystem::path& path)
{
    validate_file(AssetFileType::Mesh, path);

    auto imported = MeshImporter::import(path);

    const std::string filename = path_to_utf8(path.stem());

    std::vector<MeshHandle> handles;
    handles.reserve(imported.size());

    try
    {
        for (size_t i = 0; i < imported.size(); ++i)
        {
            auto& geometry = imported[i];

            std::string name = geometry.name.empty() ? filename : geometry.name;

            if (imported.size() > 1)
                name += " [" + std::to_string(i + 1) + "]";

            auto metadata = describe_mesh(geometry.mesh);
            auto source = m_store.store(geometry.mesh);
            const MeshHandle handle =
                m_assets.create(std::move(metadata), std::move(source), {.name = std::move(name)});
            handles.push_back(handle);

            geometry.mesh = {};
        }
        if (m_project_assets && m_project_assets->is_open())
        {
            std::vector<AssetId> assets;
            assets.reserve(handles.size());
            for (const auto handle : handles)
                assets.push_back(AssetId::from(handle));

            m_project_assets->persist(assets, m_models);
        }
    }
    catch (...)
    {
        // Roll back the registration of this file
        for (auto handle : handles)
            m_assets.destroy(handle);

        throw;
    }

    return handles;
}

ModelHandle AssetFileImporter::import_model(const std::filesystem::path& path)
{
    validate_file(AssetFileType::Model, path);

    const ModelHandle handle = m_models.load(path);
    if (!m_models.is_valid(handle))
    {
        throw std::runtime_error("Failed to register model");
    }

    try
    {
        if (m_project_assets && m_project_assets->is_open())
            m_project_assets->persist(AssetId::from(handle), m_models);
    }
    catch (...)
    {
        const auto references = m_models.get(handle)->references;
        m_models.unload(handle);
        for (auto it = references.rbegin(); it != references.rend(); ++it)
            m_assets.destroy(*it);
        throw;
    }

    return handle;
}

} // namespace omega
