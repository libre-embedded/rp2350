#include "core1.h"
#include "crt0/rvcsr.h"
#include "hal-rp2350/generated/structs/io_bank0.h"
#include "hal-rp2350/generated/structs/pads_bank0.h"
#include "hal-rp2350/generated/structs/sio.h"
#include "hazard3.h"
#include "platform.h"

namespace RP2350
{

using us_tick_t = uint64_t;

us_tick_t inline riscv_microseconds(void)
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

inline void sleep_us(us_tick_t count)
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

    /* Wait until timer interrupt is pending. */
    do
    {
        asm volatile("wfi");
    } while (!(riscv_read_csr(mip) & RVCSR_MIP_MTIP_BITS));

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
    riscv_clear_csr(mstatus, RVCSR_MSTATUS_MIE_BITS);

    /* Enable timer interrupt signal. */
    riscv_set_csr(mie, RVCSR_MIP_MTIP_BITS);

    while (1)
    {
        SIO->GPIO_OUT_XOR = 1u << LED_PIN;
        sleep_us(period);
    }
}

} // namespace RP2350

int main(void)
{
    using namespace RP2350;

    platform_init();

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
