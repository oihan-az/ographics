#include <omega_importing/importers/texture_file_importer.hpp>
#include <omega_importing/asset_file_importer.hpp>
#include <omega_importing/stb/stb_texture_reader.hpp>
#include <omega/core/filesystem/path.hpp>
#include <omega/graphics/assets/graphics_asset_system.hpp>
#include <omega/graphics/assets/loading/processed_asset_store.hpp>

#include <stdexcept>
#include <utility>

namespace omega::importing
{

void register_texture_file_importer(AssetFileImporter& importer, GraphicsAssetSystem& assets)
{
    importer.register_importer<TextureHandle>(
        {".png", ".jpg", ".jpeg", ".bmp", ".tga", ".hdr", ".psd", ".pgm", ".ppm"},
        [&assets, store = ProcessedAssetStore{}](AssetImportContext& context, const std::filesystem::path& path) mutable
        {
            TextureAsset texture;
            if (!read_stb_texture(path, texture))
                throw std::runtime_error("Failed to decode texture");

            auto metadata = describe_texture(texture);
            auto source = store.store(texture);
            const auto handle = context.create<TextureHandle>(
                [&]
                { return assets.create(std::move(metadata), std::move(source), {.name = path_to_utf8(path.stem())}); },
                [&assets](TextureHandle created) { assets.destroy(created); });

            return std::vector{handle};
        });
}

} // namespace omega::importing
