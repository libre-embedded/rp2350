#include "Core.h"
#include "GlobalLogger.h"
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
        requires(_core == 0)
    {
        /* Initialize board LED. */
        IO_BANK->set_GPIO25_CTRL_FUNCSEL(
            IO_BANK_GPIO25_CTRL_FUNCSEL::siob_proc_25);
        static_assert(LED_PIN == 25);
        SIO->GPIO_OE_SET |= 1u << LED_PIN;
        PADS_BANK->clear_GPIO_ISO(LED_PIN);

        initialize_shared(tick, core);

        /* Handle actions. */
        core.receiver.actionable_handler = [&core](
                                               const Actionable &actionable) {
            /* Add to telemetry buffer. */
            core.tx_data_buffer.template point<default_endian>(&actionable);

            // handle action
        };
    }
    inline void initialize(us_tick_t tick, Core<_core> &core)
        requires(_core == 1)
    {
        initialize_shared(tick, core);

        /* Handle actions. */
        core.receiver.actionable_handler =
            [&core](const Actionable &actionable) {
                core.log("Got action.");

                // handle action
                (void)actionable;
            };
    }

    inline void loop(us_tick_t tick, Core<_core> &core)
    {
        if (toggler.poll(tick))
        {
            SIO->GPIO_OUT_XOR = 1u << LED_PIN;
            core.log("%lu.%06lus", (uint32_t)(tick / 1000000),
                     (uint32_t)(tick % 1000000));
            LogIf(true);
        }
    }

  protected:
    Millis<millis> toggler;

    inline void initialize_shared(us_tick_t tick, Core<_core> &core)
    {
        toggler.current = tick;

        /* Set up command handling. */
        core.receiver.non_struct = [&core](const std::byte *data,
                                           std::size_t len) {
            core.command_buffer.push_n((char *)data, len);
            core.processor.poll();
            return len;
        };
        core.processor.handler = [&core](const char **words,
                                         std::size_t count) {
            // need an action struct that the cores can send each other
            // clean up rp2350 runtime

            if (!strcmp(words[0], "reset"))
            {
                // forward action to peer, then handle action self
                // constraint-based 'action handler'

                core.peer.flush_tx();
                core.log("Handling 'reset'.");
                // uart.flush_tx();

                // shutdown core1

                // signal core1 to shutdown app

                // todo - also flush sio
                // reset(false);
            }
            else if (!strcmp(words[0], "bootloader"))
            {
                // forward action to peer, then handle action self
                // constraint-based 'action handler'

                core.peer.flush_tx();
                core.log("Handling 'bootloader'.");
                // uart.flush_tx();

                // signal core1 to shutdown app

                // todo - also flush sio
                // reset(true);
            }
            else
            {
                core.log("%u words", count);
                for (std::size_t i = 0; i < count; i++)
                {
                    core.log("[%u]%s", i, words[i]);
                }
            }
        };
    }
};

} // namespace RP2350

int main(void)
{
    using namespace RP2350;

    app<ToggleApp<1337, 0>, ToggleApp<2500, 1>>();

    return 0;
}
