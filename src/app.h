#pragma once

#include "core1.h"
#include "platform.h"

namespace RP2350
{

template <class Core0App, class Core1App> void app(void)
{
    platform_init();
    launch_core1([]() { Core1App app1; });
    Core0App app0;
}

}; // namespace RP2350
