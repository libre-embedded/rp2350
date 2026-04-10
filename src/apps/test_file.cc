#include "Core.h"
#include "core1.h"
#include "crt0/rvcsr.h"
#include "hal-rp2350/generated/structs/io_bank0.h"
#include "hal-rp2350/generated/structs/pads_bank0.h"
#include "hal-rp2350/generated/structs/sio.h"
#include "hazard3.h"
#include "platform.h"

namespace RP2350
{

#define LED_PIN 25u

template <uint8_t _core> inline void blink_loop(us_tick_t period)
{
    /* Disable interrupt (dispatch). */
    riscv_clear_csr(mstatus, RVCSR_MSTATUS_MIE_BITS);

    /* Enable timer interrupt signal. */
    riscv_set_csr(mie, RVCSR_MIP_MTIP_BITS);

    auto &core = get_core<_core>();
    while (1)
    {
        SIO->GPIO_OUT_XOR = 1u << LED_PIN;
        core.sleep_us(period);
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
    launch_core1([]() { blink_loop<1>(333333); });
    blink_loop<0>(250000);

    return 0;
}
