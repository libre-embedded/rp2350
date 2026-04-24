#include "Core.h"

namespace RP2350
{

/* Store in separate banks. */
alignas(65536) static Core<0> core0;
alignas(65536) static Core<1> core1;

Core<0> &get_core0(void)
{
    return core0;
}
Core<1> &get_core1(void)
{
    return core1;
}

} // namespace RP2350
