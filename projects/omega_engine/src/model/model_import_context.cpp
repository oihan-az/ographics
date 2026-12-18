#include <omega/model/model_import_context.hpp>

#include <omega/graphics/assets/graphics_asset_system.hpp>
#include <omega/assets/imported_model.hpp>

#include <stdexcept>

namespace omega
{

void ModelImportContext::own(AssetId id)
{
    if (owns(id))
        throw std::invalid_argument("Model import factory returned an already owned asset");

    if (!m_assets.retain(id))
    {
        m_assets.destroy(id);
        throw std::runtime_error("Failed to retain model asset");
    }

    try
    {
        m_owned.insert(id);
        m_created.push_back(id);
    }
    catch (...)
    {
        m_owned.erase(id);
        m_assets.release(id);
        m_assets.destroy(id);
        throw;
    }
}

TextureHandle ModelImportContext::resolve_texture(uint32_t index) const
{
    if (index == invalid_imported_index)
        return {};
    if (index >= m_textures.size())
        throw std::out_of_range("Invalid imported texture index");
    return m_textures[index];
}

bool ModelImportContext::owns(AssetId id) const
{
    return m_owned.contains(id);
}

} // namespace omega
