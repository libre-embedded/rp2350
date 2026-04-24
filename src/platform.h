#pragma once

namespace RP2350
{

#ifndef LED_PIN
#define LED_PIN 25u
#endif

void platform_init(bool default_io);

} // namespace RP2350
