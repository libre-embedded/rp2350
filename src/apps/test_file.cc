#include "Core.h"
#include "core1.h"
#include "crt0/rvcsr.h"
#include "hal-rp2350/generated/structs/io_bank.h"
#include "hal-rp2350/generated/structs/pads_bank.h"
#include "hal-rp2350/generated/structs/sio.h"
#include "hazard3.h"
#include "platform.h"

namespace RP2350
{

#define LED_PIN 25u

template <uint8_t _core> inline void blink_loop(us_tick_t period)
{
    auto &core = get_core<_core>();

    core.initialize();

    while (1)
    {
        SIO->GPIO_OUT_XOR = 1u << LED_PIN;
        core.sleep_us(period);

        // add uart poll
        core.peer.poll();

        // external irq testing
        if (!_core)
        {
        }
    }
}

} // namespace RP2350

int main(void)
{
    using namespace RP2350;

    platform_init();

    /* Initialize board LED. */
    IO_BANK->set_GPIO25_CTRL_FUNCSEL(
        IO_BANK_GPIO25_CTRL_FUNCSEL::siob_proc_25);
    SIO->GPIO_OE_SET = 1u << LED_PIN;
    PADS_BANK->clear_GPIO_ISO(LED_PIN);

    // set up dma uart cobs

    /* Run cores. */
    launch_core1([]() { blink_loop<1>(333333); });
    blink_loop<0>(250000);

    return 0;
}
