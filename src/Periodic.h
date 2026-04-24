#pragma once

#include <cstdint>

namespace RP2350
{

using us_tick_t = uint64_t;

template <uint32_t count_us> struct Periodic
{
    inline bool poll(us_tick_t tick)
    {
        auto result = tick >= current + count_us;
        if (result)
        {
            current = tick;
        }
        return result;
    }

    us_tick_t current;
};
template <uint32_t count_ms> using Millis = Periodic<count_ms * 1000>;
template <uint32_t count_s> using Seconds = Millis<count_s * 1000>;

} // namespace RP2350
