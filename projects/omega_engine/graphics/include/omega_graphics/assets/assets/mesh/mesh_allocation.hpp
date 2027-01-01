#ifndef OMEGA_GRAPHICS_ASSET_MESH_ALLOCATION_HPP
#define OMEGA_GRAPHICS_ASSET_MESH_ALLOCATION_HPP

#include <omega_graphics/assets/assets/mesh/geometry_page.hpp>

#include <exception>
#include <memory>

namespace omega::asset_detail
{

template <typename TPage> class PageRange
{
  public:
    PageRange() = default;

    PageRange(const PageRange&) = delete;
    PageRange& operator=(const PageRange&) = delete;

    PageRange(PageRange&&) noexcept = default;
    PageRange& operator=(PageRange&&) = delete;

    ~PageRange() noexcept
    {
        if (m_page && !m_page->release(m_first, m_count))
            std::terminate();
    }

    [[nodiscard]] bool try_allocate(const std::shared_ptr<TPage>& page, uint32_t count)
    {
        if (m_page || !page || !count || !page->allocate(count, m_first))
            return false;

        m_page = page;
        m_count = count;

        return true;
    }

    TPage* page() const noexcept { return m_page.get(); }

    uint32_t first() const noexcept { return m_page ? m_first : 0; }

    uint32_t count() const noexcept { return m_page ? m_count : 0; }

  private:
    std::shared_ptr<TPage> m_page;

    uint32_t m_first = 0;
    uint32_t m_count = 0;
};

struct MeshAllocation
{
    PageRange<VertexPage> vertices;
    PageRange<IndexPage> indices;
};

} // namespace omega::asset_detail

#endif // OMEGA_GRAPHICS_ASSET_MESH_ALLOCATION_HPP
