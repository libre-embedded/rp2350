#include "Core.h"
#include "app.h"
#include "core1.h"
#include "crt0/rvcsr.h"
#include "hal-rp2350/generated/structs/sio.h"
#include "hazard3.h"
#include "platform.h"

namespace RP2350
{

#ifndef LED_PIN
#define LED_PIN 25u
#endif

template <uint32_t millis, uint8_t _core>
class ToggleApp : public Core<_core>::App<ToggleApp<millis, _core>>
{
  public:
    inline void initialize(us_tick_t tick, Core<_core> &core)
    {
        (void)tick;
        (void)core;

        if (!_core)
        {
            /* Initialize board LED. */
            IO_BANK->set_GPIO25_CTRL_FUNCSEL(
                IO_BANK_GPIO25_CTRL_FUNCSEL::siob_proc_25);
            static_assert(LED_PIN == 25);
            SIO->GPIO_OE_SET |= 1u << LED_PIN;
            PADS_BANK->clear_GPIO_ISO(LED_PIN);

            /* interrupt testing */
            auto &inst = Interrupts::singleton();
            inst.set_handler(
                []() {
                    Interrupts::set_isr_force(Interrupts::IRQ::SPARE_0, false);
                    Interrupts::set_isr_force(Interrupts::IRQ::SPARE_1, true);
                },
                Interrupts::IRQ::SPARE_0);
            inst.set_handler(
                []() {
                    Interrupts::set_isr_force(Interrupts::IRQ::SPARE_1, false);
                },
                Interrupts::IRQ::SPARE_1);
        }
    }

    inline void loop(us_tick_t tick, Core<_core> &core)
    {
        SIO->GPIO_OUT_XOR = 1u << LED_PIN;

        if (!_core)
        {
            Interrupts::set_isr_force(Interrupts::IRQ::SPARE_0, true);
        }

        core.log("%lu.%06lus", (uint32_t)(tick / 1000000),
                 (uint32_t)(tick % 1000000));

        core.sleep_us(millis * 1000);
    }
};

} // namespace RP2350

int main(void)
{
    using namespace RP2350;

    app<ToggleApp<250, 0>, ToggleApp<333, 1>>();

    return 0;
}
