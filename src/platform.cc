#include "platform.h"
#include "hal-rp2350/generated/structs/clocks.h"
#include "hal-rp2350/generated/structs/io_bank.h"
#include "hal-rp2350/generated/structs/pads_bank.h"
#include "hal-rp2350/generated/structs/pll_sys.h"
#include "hal-rp2350/generated/structs/sio.h"
#include "hal-rp2350/generated/structs/ticks.h"
#include "hal-rp2350/generated/structs/xosc.h"
#include "hazard3.h"
#include "resets.h"

namespace RP2350
{

static inline void enable_xosc(void)
{
    XOSC->set_CTRL_ENABLE(XOSC_CTRL_ENABLE::ENABLE);
    while (!XOSC->get_STATUS_STABLE())
    {
        ;
    }
}

/*
#include "hal-rp2350/generated/structs/timer.h"
us_tick_t microseconds(void)
{
    auto *timer = SIO->CPUID ? TIMER1 : TIMER0;
    auto lo = timer->TIMELR;
    auto hi = timer->TIMEHR;
    return ((us_tick_t)hi << 32u) | lo;
}
*/

static inline void clock_init(void)
{
    /* Disable peripheral clock. */
    CLOCKS->clear_CLK_PERI_CTRL_ENABLE();

    /* Setup external oscillator. */
    enable_xosc();

    /* Switch reference clock to external oscillator. */
    CLOCKS->set_CLK_REF_CTRL_SRC(CLOCKS_CLK_REF_CTRL_SRC::xosc_clksrc);
    while (CLOCKS->CLK_REF_SELECTED !=
           (1 << std::to_underlying(CLOCKS_CLK_REF_CTRL_SRC::xosc_clksrc)))
    {
        ;
    }

    /* Start 1us timer tick. */
    /*
    BOUNCE(TIMER0);
    BOUNCE(TIMER1);
    TICKS->clear_TIMER0_CTRL_ENABLE();
    TICKS->clear_TIMER1_CTRL_ENABLE();
    */
    SIO->clear_MTIME_CTRL_EN();
    TICKS->clear_RISCV_CTRL_ENABLE();
    /*
    TICKS->set_TIMER0_CYCLES(12);
    TICKS->set_TIMER1_CYCLES(12);
    */
    TICKS->set_RISCV_CYCLES(12);
    /*
    TICKS->set_TIMER0_CTRL_ENABLE();
    TICKS->set_TIMER1_CTRL_ENABLE();
    */
    TICKS->set_RISCV_CTRL_ENABLE();
    SIO->set_MTIME_CTRL_EN();

    /* Ensure system clock is using reference clock. */
    CLOCKS->clear_CLK_SYS_CTRL_SRC();
    while (CLOCKS->get_CLK_SYS_SELECTED() != 1)
    {
        ;
    }

    /* Configure system PLL. */
    BOUNCE(PLL_SYS);
    PLL_SYS->set_CS_REFDIV(1);
    PLL_SYS->set_FBDIV_INT(144);

    /* Turn on power and VCO. */
    PLL_SYS->set_PWR(false /* PD */, true /* DSMPD */, true /* POSTDIVPD */,
                     false /* VCOPD */);
    while (!PLL_SYS->get_CS_LOCK())
    {
        ;
    }

    /* Set up post dividers. */
    PLL_SYS->set_PRIM_POSTDIV1(6);
    PLL_SYS->set_PRIM_POSTDIV2(2);
    PLL_SYS->clear_PWR_POSTDIVPD();

    /* Switch system clock to PLL. */
    CLOCKS->set_CLK_SYS_CTRL_AUXSRC(
        CLOCKS_CLK_SYS_CTRL_AUXSRC::clksrc_pll_sys);
    CLOCKS->set_CLK_SYS_CTRL_SRC();
    while (CLOCKS->CLK_SYS_SELECTED != 2)
    {
        ;
    }

    /* Enable peripheral clock. */
    CLOCKS->set_CLK_PERI_CTRL_AUXSRC(CLOCKS_CLK_PERI_CTRL_AUXSRC::clk_sys);
    CLOCKS->set_CLK_PERI_CTRL_ENABLE();

    /* Configure USB PLL. */
    BOUNCE(PLL_USB);
    PLL_USB->set_CS_REFDIV(1);
    PLL_USB->set_FBDIV_INT(100);

    /* Turn on power and VCO. */
    PLL_USB->set_PWR(false /* PD */, true /* DSMPD */, true /* POSTDIVPD */,
                     false /* VCOPD */);
    while (!PLL_USB->get_CS_LOCK())
    {
        ;
    }

    /* Set up post dividers. */
    PLL_USB->set_PRIM_POSTDIV1(5);
    PLL_USB->set_PRIM_POSTDIV2(5);
    PLL_USB->clear_PWR_POSTDIVPD();

    /* Switch ADC to USB PLL. */
    CLOCKS->set_CLK_ADC_CTRL_AUXSRC(
        CLOCKS_CLK_ADC_CTRL_AUXSRC::clksrc_pll_usb);
    CLOCKS->set_CLK_ADC_CTRL_ENABLE();

    /*
    CLOCKS->clear_CLK_GPOUT0_CTRL_ENABLE();
    PADS_BANK0->clear_GPIO13_ISO();
    IO_BANK0->set_GPIO13_CTRL_FUNCSEL(
        IO_BANK0_GPIO13_CTRL_FUNCSEL::clocks_gpout_0);
    CLOCKS->set_CLK_GPOUT0_DIV(0, 144);
    CLOCKS->set_CLK_GPOUT0_CTRL_AUXSRC(CLOCKS_CLK_GPOUT0_CTRL_AUXSRC::clk_sys);
    CLOCKS->set_CLK_GPOUT0_CTRL_ENABLE();
    */
}

extern "C" void runtime_init_per_core_h3_irq_registers(void);
extern "C" uint32_t __vectors;
void platform_init(bool default_io)
{
    /* Install stack protection? */

    /* Set interrupt vector register. */
    riscv_write_csr(mtvec, (uintptr_t)&__vectors + 1);

    runtime_init_per_core_h3_irq_registers();

    clock_init();

    /* Reset subsystems. */
    BOUNCE(PADS_BANK0);
    BOUNCE(IO_BANK0);
    BOUNCE(ADC);
    BOUNCE(DMA);
    BOUNCE(UART0);
    BOUNCE(UART1);
    BOUNCE(PIO0);
    BOUNCE(PIO1);
    BOUNCE(PIO2);
    BOUNCE(PWM);
    BOUNCE(TRNG);

    /* Reset spinlocks. */
    for (std::size_t i = 0; i < sio::SPINLOCKS_length; i++)
    {
        SIO->SPINLOCKS[i] = 1;
    }

    if (default_io)
    {
        /* Initialize board LED. */
        IO_BANK->set_GPIO25_CTRL_FUNCSEL(
            IO_BANK_GPIO25_CTRL_FUNCSEL::siob_proc_25);
        static_assert(LED_PIN == 25);
        SIO->GPIO_OE_SET = 1u << LED_PIN;
        PADS_BANK->clear_GPIO_ISO(LED_PIN);
    }
}

/* Minimum-required image metadata. */
__attribute__((
    section(".init.after"))) static const uint32_t boilerplate[5] = {
    0xffffded3, 0x11010142, 0x000001ff, 0x00000000, 0xab123579};

} // namespace RP2350
