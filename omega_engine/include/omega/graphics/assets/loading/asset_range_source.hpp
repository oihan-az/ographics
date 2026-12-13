#ifndef OMEGA_GRAPHICS_ASSET_RANGE_SOURCE_HPP
#define OMEGA_GRAPHICS_ASSET_RANGE_SOURCE_HPP

#include <cstddef>
#include <cstdint>
#include <functional>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace omega
{

class AssetRangeSource
{
  public:
    using Reader = std::function<void(size_t region, uint64_t offset, std::span<std::byte> destination)>;

    AssetRangeSource(std::vector<uint64_t> region_sizes, Reader reader)
        : m_region_sizes(std::move(region_sizes)), m_reader(std::move(reader))
    {
        if (!m_reader)
            throw std::invalid_argument("Missing range reader");
    }

    const std::vector<uint64_t>& region_sizes() const
    {
        return m_region_sizes;
    }

    void read(size_t region, uint64_t offset, std::span<std::byte> destination) const
    {
        const uint64_t size = m_region_sizes.at(region);

        if (offset > size || destination.size() > size - offset)
        {
            throw std::out_of_range("Invalid asset read range");
        }

        if (!destination.empty())
            m_reader(region, offset, destination);
    }

  private:
    std::vector<uint64_t> m_region_sizes;

    Reader m_reader;
};

} // namespace omega

#endif OMEGA_GRAPHICS_ASSET_RANGE_SOURCE_HPP