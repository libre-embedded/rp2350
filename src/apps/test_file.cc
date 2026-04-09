#include "hal-rp2350/generated/structs/clocks.h"
#include "hal-rp2350/generated/structs/io_bank0.h"
#include "hal-rp2350/generated/structs/pads_bank0.h"
#include "hal-rp2350/generated/structs/pll_sys.h"
#include "hal-rp2350/generated/structs/resets.h"
#include "hal-rp2350/generated/structs/sio.h"
#include "hal-rp2350/generated/structs/ticks.h"
#include "hal-rp2350/generated/structs/xosc.h"

#ifndef BOUNCE
#define BOUNCE(param)                                                         \
    RESETS->set_RESET_##param();                                              \
    RESETS->clear_RESET_##param();                                            \
    while (!RESETS->get_RESET_DONE_##param())                                 \
    {                                                                         \
        ;                                                                     \
    }
#endif

namespace RP2350
{

inline void blink_loop(void)
{
    PADS_BANK0->clear_GPIO25_ISO();

    IO_BANK0->set_GPIO25_CTRL_FUNCSEL(
        IO_BANK0_GPIO25_CTRL_FUNCSEL::siob_proc_25);
    SIO->GPIO_OE_SET = 1u << 25u;

    float a = 1.0f;
    while (1)
    {
        SIO->GPIO_OUT_XOR = 1u << 25u;

        for (int i = 0; i < 500000; i++)
        {
            a *= 2.0f;
            a /= 2.0f;
        }
    }
}

static void enable_xosc(void)
{
    XOSC->set_CTRL_ENABLE(XOSC_CTRL_ENABLE::ENABLE);
    while (!XOSC->get_STATUS_STABLE())
    {
        ;
    }
}

void clock_init(void)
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
    BOUNCE(TIMER0);
    BOUNCE(TIMER1);
    // ticks (need to bounce timers _CYCLES)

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
}

} // namespace RP2350

int main(void)
{
    using namespace RP2350;

    clock_init();

    /* Reset subsystems. */
    BOUNCE(PADS_BANK0);
    BOUNCE(IO_BANK0);
    BOUNCE(ADC);

    /* temporary */
    CLOCKS->clear_CLK_GPOUT0_CTRL_ENABLE();
    PADS_BANK0->clear_GPIO13_ISO();
    IO_BANK0->set_GPIO13_CTRL_FUNCSEL(
        IO_BANK0_GPIO13_CTRL_FUNCSEL::clocks_gpout_0);
    CLOCKS->set_CLK_GPOUT0_DIV(0, 144);
    CLOCKS->set_CLK_GPOUT0_CTRL_AUXSRC(CLOCKS_CLK_GPOUT0_CTRL_AUXSRC::clk_sys);
    CLOCKS->set_CLK_GPOUT0_CTRL_ENABLE();

    blink_loop();

    return 0;
}
