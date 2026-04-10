#include "core1.h"
#include "hal-rp2350/generated/structs/clocks.h"
#include "hal-rp2350/generated/structs/io_bank0.h"
#include "hal-rp2350/generated/structs/pads_bank0.h"
#include "hal-rp2350/generated/structs/sio.h"
#include "hal-rp2350/generated/structs/timer.h"
#include "hazard3.h"
#include "platform.h"

namespace RP2350
{

using us_tick_t = uint64_t;

/*
us_tick_t microseconds(void)
{
    auto *timer = SIO->CPUID ? TIMER1 : TIMER0;
    auto lo = timer->TIMELR;
    auto hi = timer->TIMEHR;
    return ((us_tick_t)hi << 32u) | lo;
}
*/

us_tick_t riscv_microseconds(void)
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

inline void busy_wait_us(us_tick_t count)
{
    auto target = riscv_microseconds() + count;

    /* Set up compare. */
    SIO->MTIMECMP = 0xffffffff;
    SIO->MTIMECMPH = target >> 32u;
    SIO->MTIMECMP = target & 0xffffffff;

    /* Set interrupt enable. */
    if (SIO->CPUID)
    {
        SIO->set_RISCV_SOFTIRQ_CORE1_SET();
    }
    else
    {
        SIO->set_RISCV_SOFTIRQ_CORE0_SET();
    }

    asm volatile("wfi");

    /* Clear interrupt enable. */
    if (SIO->CPUID)
    {
        SIO->set_RISCV_SOFTIRQ_CORE1_CLR();
    }
    else
    {
        SIO->set_RISCV_SOFTIRQ_CORE0_CLR();
    }
}

#define LED_PIN 25u

inline void blink_loop(us_tick_t period)
{
    /* Disable interrupt (dispatch). */
    riscv_clear_csr(mstatus, 1u << 3u);

    /* Enable timer interrupt signal. */
    riscv_set_csr(mie, 1u << 7u);

    while (1)
    {
        SIO->GPIO_OUT_XOR = 1u << LED_PIN;
        busy_wait_us(period);
    }
}

} // namespace RP2350

int main(void)
{
    using namespace RP2350;

    platform_init();

    /*
    CLOCKS->clear_CLK_GPOUT0_CTRL_ENABLE();
    PADS_BANK0->clear_GPIO13_ISO();
    IO_BANK0->set_GPIO13_CTRL_FUNCSEL(
        IO_BANK0_GPIO13_CTRL_FUNCSEL::clocks_gpout_0);
    CLOCKS->set_CLK_GPOUT0_DIV(0, 144);
    CLOCKS->set_CLK_GPOUT0_CTRL_AUXSRC(CLOCKS_CLK_GPOUT0_CTRL_AUXSRC::clk_sys);
    CLOCKS->set_CLK_GPOUT0_CTRL_ENABLE();
    */

    /* Initialize board LED. */
    PADS_BANK0->clear_GPIO25_ISO();
    IO_BANK0->set_GPIO25_CTRL_FUNCSEL(
        IO_BANK0_GPIO25_CTRL_FUNCSEL::siob_proc_25);
    SIO->GPIO_OE_SET = 1u << LED_PIN;

    // set up dma uart cobs

    /* Run cores. */
    launch_core1([]() { blink_loop(333333); });
    blink_loop(250000);

    return 0;
}
