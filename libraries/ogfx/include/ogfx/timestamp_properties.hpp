#ifndef OGFX_TIMESTAMP_PROPERTIES_HPP
#define OGFX_TIMESTAMP_PROPERTIES_HPP

#include <cstdint>
#include <stdexcept>

namespace ogfx
{

struct TimestampProperties
{
    double period_ns = 0.0;
    uint32_t valid_bits = 0;

    bool supported() const
    {
        return period_ns > 0.0 && valid_bits > 0 && valid_bits <= 64;
    }

    double elapsed_ns(uint64_t begin, uint64_t end) const
    {
        if (!supported())
        {
            throw std::logic_error("Timestamp queries are not supported");
        }

        uint64_t elapsed = end - begin;
        if (valid_bits < 64)
        {
            const uint64_t mask = (uint64_t{1} << valid_bits) - 1;
            elapsed &= mask;
        }

        return static_cast<double>(elapsed) * period_ns;
    }

    double elapsed_ms(uint64_t begin, uint64_t end) const
    {
        return elapsed_ns(begin, end) / 1'000'000.0;
    }
};

} // namespace ogfx

#endif // OGFX_TIMESTAMP_PROPERTIES_HPP