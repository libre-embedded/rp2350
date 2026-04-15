#include "Core.h"
#include "app.h"
#include "core1.h"
#include "crt0/rvcsr.h"
#include "hal-rp2350/generated/structs/sio.h"
#include "hazard3.h"
#include "platform.h"

namespace RP2350
{

void woo0(void)
{
}

void woo1(void)
{
}

template <uint32_t millis, uint8_t _core>
class ToggleApp : public Core<_core>::App<ToggleApp<millis, _core>>
{
  public:
    inline void initialize(us_tick_t tick, Core<_core> &core)
    {
        (void)tick;

        if (!_core)
        {
            /* Forward messages from core1. */
            core.peer.decoder.callback =
                [&core](const Core<_core>::Sio::Decoder::Array &message,
                        std::size_t len) {
                    core.uart.blocking_write((const char *)message.data(),
                                             len);
                };

            /* interrupt testing */
            auto &inst = Interrupts::singleton();
            inst.set_handler(
                []() {
                    Interrupts::set_isr_force(Interrupts::IRQ::SPARE_0, false);
                    Interrupts::set_isr_force(Interrupts::IRQ::SPARE_1, true);
                    woo0();
                },
                Interrupts::IRQ::SPARE_0);
            inst.set_handler(
                []() {
                    Interrupts::set_isr_force(Interrupts::IRQ::SPARE_1, false);
                    woo1();
                },
                Interrupts::IRQ::SPARE_1);
        }
    }

    inline void loop(us_tick_t tick, Core<_core> &core)
    {
        SIO->GPIO_OUT_XOR = 1u << LED_PIN;

        core.sleep_us(millis * 1000);

        if (!_core)
        {
            Interrupts::set_isr_force(Interrupts::IRQ::SPARE_0, true);
            core.uart.log("%lu.%06lus", (uint32_t)(tick / 1000000),
                          (uint32_t)(tick % 1000000));
        }
        else
        {
            core.peer.log("%lu.%06lus", (uint32_t)(tick / 1000000),
                          (uint32_t)(tick % 1000000));
        }
    }
};

} // namespace RP2350

int main(void)
{
    using namespace RP2350;

    app<ToggleApp<500, 0>, ToggleApp<333, 1>>();

    return 0;
}
