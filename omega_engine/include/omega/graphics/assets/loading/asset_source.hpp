#ifndef OMEGA_GRAPHICS_ASSET_SOURCE_HPP
#define OMEGA_GRAPHICS_ASSET_SOURCE_HPP

#include <omega/graphics/assets/loading/asset_range_source.hpp>

#include <functional>
#include <memory>
#include <type_traits>
#include <utility>

namespace omega
{

template <typename T> class AssetSource
{
  public:
    using Loader = std::function<T()>;

    AssetSource() = default;

    template <typename F>
        requires std::is_invocable_r_v<T, F&>
    AssetSource(F loader) : m_loader(std::move(loader))
    {
    }

    AssetSource(Loader loader, std::shared_ptr<const AssetRangeSource> ranges)
        : m_loader(std::move(loader)), m_ranges(std::move(ranges))
    {
    }

    explicit operator bool() const
    {
        return static_cast<bool>(m_loader);
    }

    T operator()() const
    {
        return m_loader();
    }

    bool supports_ranges() const
    {
        return static_cast<bool>(m_ranges);
    }

    std::shared_ptr<const AssetRangeSource> ranges() const
    {
        return m_ranges;
    }

  private:
    Loader m_loader;

    std::shared_ptr<const AssetRangeSource> m_ranges;
};

template <typename M, typename P> 
void validate_asset_source(const M& metadata, const AssetSource<P>& source)
{
    if (!source.supports_ranges())
        return;

    if (!source)
        throw std::invalid_argument("Range source has no full payload loader");

    const auto ranges = source.ranges();
    const auto& sizes = ranges->region_sizes();
    if (sizes.size() != metadata.region_count())
        throw std::invalid_argument("Asset source region count mismatch");

    for (size_t i = 0; i < sizes.size(); ++i)
    {
        if (sizes[i] != metadata.region_size(i))
        {
            throw std::invalid_argument("Asset source region size mismatch");
        }
    }
}

} // namespace omega

#endif OMEGA_GRAPHICS_ASSET_SOURCE_HPP
