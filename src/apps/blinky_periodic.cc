#include "Core.h"
#include "GlobalLogger.h"
#include "Pio.h"
#include "PioWriter.h"
#include "app.h"
#include "core1.h"
#include "crt0/rvcsr.h"
#include "hal-rp2350/generated/structs/sio.h"
#include "hazard3.h"
#include "platform.h"

namespace RP2350
{

#ifndef BLED_PIN
#define BLED_PIN 25u
#endif

#ifndef RGB_LED_PIN
#define RGB_LED_PIN 15u
#endif

template <uint32_t millis, uint8_t _core>
class ToggleApp : public Core<_core>::App<ToggleApp<millis, _core>>
{
  public:
    static constexpr uint8_t sm_index = 0;

    inline void initialize(us_tick_t tick, Core<_core> &core)
        requires(_core == 0)
    {
        /* Initialize board LED. */
        IO_BANK->set_GPIO25_CTRL_FUNCSEL(
            IO_BANK_GPIO25_CTRL_FUNCSEL::siob_proc_25);
        SIO->GPIO_OE_SET |= 1u << BLED_PIN;
        PADS_BANK->clear_GPIO_ISO(BLED_PIN);

        initialize_shared(tick, core);

        /* Handle actions. */
        core.receiver.actionable_handler = [&core](
                                               const Actionable &actionable) {
            /* Add to telemetry buffer. */
            core.tx_data_buffer.template point<default_endian>(&actionable);

            // handle action
        };

        /* Initialize RGB LED pin. */
        IO_BANK->set_GPIO15_CTRL_FUNCSEL(IO_BANK_GPIO15_CTRL_FUNCSEL::pio0_15);
        PADS_BANK->clear_GPIO_ISO(RGB_LED_PIN);

        auto *instance = PIO0;
        auto writer = PioProgramWriter(instance);

        static constexpr uint8_t T1 = 3u;
        static constexpr uint8_t T2 = 2u;
        static constexpr uint8_t T3 = 5u;

        auto base = writer.write_instr(Pio::out<1, Pio::OutDst::X, T3 - 1>());
        writer.write_instr(
            Pio::jmp<Pio::JmpOp::NOT_X, ((1u << 4u) | (T1 - 1))>(base + 3));
        writer.write_instr(
            Pio::jmp<Pio::JmpOp::ALWAYS, ((1u << 4u) | (T2 - 1))>(base));
        auto wrap = writer.write_instr(Pio::nop<T2 - 1>());

        auto &sm = instance->SM[sm_index];
        sm.set_CLKDIV(0, 18); // 144M / (800k * (T1 + T2 + T3))
        sm.set_EXECCTRL(SM_EXECCTRL_STATUS_N::IRQ, SM_EXECCTRL_STATUS_SEL::IRQ,
                        base, wrap, false, false, 0, 0, false, false);
        sm.set_SHIFTCTRL(0, false, false, false, true, false, false, 0, 24,
                         true, false);
        sm.set_PINCTRL(RGB_LED_PIN, RGB_LED_PIN, RGB_LED_PIN, 0, 1, 1, 1);

        /* Enable state machine. */
        instance->set_CTRL_SM_ENABLE(1u << sm_index);

        /* Set pin to output. */
        sm.INSTR = Pio::set<Pio::SetDst::PINDIRS, 1>();

        /* Handle RGB LED messages. */
        for (uint8_t i = 0u; i < RgbDemo::leds_length; i++)
        {
            PIO0->TXF[sm_index] = 0u;
        }
        core.receiver.rgb_demo_handler = [&core](const RgbDemo &rgb_demo) {
            core.tx_data_buffer.template point<default_endian>(&rgb_demo);

            for (uint8_t i = 0u; i < RgbDemo::leds_length; i++)
            {
                auto &rgb = rgb_demo.leds[i];
                PIO0->TXF[sm_index] =
                    (rgb.green << 24u) | (rgb.red << 16u) | (rgb.blue << 8u);
            }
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
            SIO->GPIO_OUT_XOR = 1u << BLED_PIN;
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
