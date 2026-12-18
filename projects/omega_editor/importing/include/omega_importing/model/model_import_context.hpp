#ifndef OMEGA_IMPORTING_MODEL_IMPORT_CONTEXT_HPP
#define OMEGA_IMPORTING_MODEL_IMPORT_CONTEXT_HPP

#include <omega_importing/asset_file_importer.hpp>
#include <omega_graphics/assets/graphics_asset_system.hpp>

#include <span>
#include <type_traits>
#include <utility>

namespace omega::importing
{

class ModelImportContext
{
  public:
    ModelImportContext(AssetImportContext& transaction, GraphicsAssetSystem& assets,
                       std::span<const TextureHandle> textures)
        : m_transaction(transaction), m_assets(assets), m_textures(textures)
    {
    }

    template <typename TFactory> auto create(TFactory&& factory)
    {
        using THandle = std::invoke_result_t<TFactory, GraphicsAssetSystem&>;
        return m_transaction.create<THandle>([&] { return std::invoke(std::forward<TFactory>(factory), m_assets); },
                                             [&assets = m_assets](THandle handle) { assets.destroy(handle); });
    }

    TextureHandle resolve_texture(uint32_t index) const;
    bool owns(ErasedHandle id) const { return m_transaction.owns(id); }

  private:
    AssetImportContext& m_transaction;
    GraphicsAssetSystem& m_assets;
    std::span<const TextureHandle> m_textures;
};

} // namespace omega::importing

#endif // OMEGA_IMPORTING_MODEL_IMPORT_CONTEXT_HPP
