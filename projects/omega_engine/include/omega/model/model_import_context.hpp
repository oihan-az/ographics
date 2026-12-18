#ifndef OMEGA_MODEL_IMPORT_CONTEXT_HPP
#define OMEGA_MODEL_IMPORT_CONTEXT_HPP

#include <omega/graphics/assets/core/asset_id.hpp>
#include <omega/texture/texture_handle.hpp>

#include <span>
#include <utility>
#include <unordered_set>
#include <vector>

namespace omega
{

class GraphicsAssetSystem;
class ModelSystem;

// Records every asset created by the model import transaction
class ModelImportContext
{
  public:
    template <typename TFactory> auto create(TFactory&& factory)
    {
        auto handle = std::forward<TFactory>(factory)(m_assets);
        own(AssetId::from(handle));
        return handle;
    }

    TextureHandle resolve_texture(uint32_t index) const;
    bool owns(AssetId id) const;

    ModelImportContext(const ModelImportContext&) = delete;
    ModelImportContext& operator=(const ModelImportContext&) = delete;

  private:
    friend class ModelSystem;

    ModelImportContext(GraphicsAssetSystem& assets, std::vector<AssetId>& created)
        : m_assets(assets), m_created(created)
    {
    }

    void own(AssetId id);

    GraphicsAssetSystem& m_assets;
    std::vector<AssetId>& m_created;
    std::span<const TextureHandle> m_textures;
    std::unordered_set<AssetId, AssetIdHash> m_owned;
};

} // namespace omega

#endif // OMEGA_MODEL_IMPORT_CONTEXT_HPP
