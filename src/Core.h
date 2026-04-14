#pragma once

#include "CobsSio.h"
#include "CobsUart.h"
#include "crt0/rvcsr.h"
#include "hal-rp2350/generated/structs/sio.h"
#include "hazard3.h"

namespace RP2350
{

template <uint8_t _core> struct Core;
Core<0> &get_core0(void);
Core<1> &get_core1(void);
template <uint8_t core>
Core<core> &get_core(void)
    requires(core == 0)
{
    return get_core0();
}
template <uint8_t core>
Core<core> &get_core(void)
    requires(core == 1)
{
    return get_core1();
}

using us_tick_t = uint64_t;

template <uint8_t _core> class Core
{
    static_assert(_core < 2);

  public:
    static constexpr auto core = _core;

    using Uart = CobsUart<_core>;
    using Sio = CobsSio<Uart::TxBuffer::Depth>;

    Core()
    {
    }

    inline void sleep_us(us_tick_t count)
        requires(_core == 0)
    {
        mtime_cmp(count);
        wait_for_timer_interrupt();
    }

    inline void sleep_us(us_tick_t count)
        requires(_core == 1)
    {
        mtime_cmp(count);
        wait_for_timer_interrupt();
    }

    static inline us_tick_t microseconds(void)
    {
        uint32_t h0, l, h1;
        do
        {
            h0 = SIO->MTIMEH;
            l = SIO->MTIME;
            h1 = SIO->MTIMEH;
        } while (h0 != h1);
        return l | (us_tick_t)h1 << 32u;
    }

    inline void initialize(void)
    {
        uart.initialize();
        peer.initialize();
    }

    Uart uart;
    Sio peer;

  protected:
    inline void wait_for_timer_interrupt(void)
    {
        /* Enable interrupt signal (cleared by handler). */
        riscv_set_csr(mie, RVCSR_MIE_MTIE_BITS);

        /* Wait for timer-interrupt-pending bit. */
        do
        {
            asm volatile("wfi");
        } while (!(riscv_read_csr(mip) & RVCSR_MIP_MTIP_BITS));
    }

    inline void mtime_cmp(us_tick_t count)
    {
        auto target = microseconds() + count;
        SIO->MTIMECMP = 0xffffffff;
        SIO->MTIMECMPH = target >> 32u;
        SIO->MTIMECMP = target & 0xffffffff;
    }
};

} // namespace RP2350
