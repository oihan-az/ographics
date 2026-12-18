#include <omega_importing/model/model_import_context.hpp>

#include <omega_graphics/assets/graphics_asset_system.hpp>
#include <omega_importing/imported_index.hpp>

#include <stdexcept>

namespace omega::importing
{

TextureHandle ModelImportContext::resolve_texture(uint32_t index) const
{
    if (index == invalid_imported_index)
        return {};
    if (index >= m_textures.size())
        throw std::out_of_range("Invalid imported texture index");
    return m_textures[index];
}

} // namespace omega::importing
