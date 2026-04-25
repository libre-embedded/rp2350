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

template <uint32_t millis, uint8_t _core>
class ToggleApp : public Core<_core>::App<ToggleApp<millis, _core>>
{
  public:
    inline void initialize(us_tick_t tick, Core<_core> &core)
    {
        toggler.current = tick;

        if (!_core)
        {
            /* Forward messages from core1. */
            core.peer.decoder.callback =
                [&core](const Core<_core>::Sio::Decoder::Array &message,
                        std::size_t len) {
                    core.uart.blocking_write((const char *)message.data(),
                                             len);
                };
        }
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
};

} // namespace RP2350

int main(void)
{
    using namespace RP2350;

    app<ToggleApp<250, 0>, ToggleApp<333, 1>>();

    return 0;
}
