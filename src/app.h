#pragma once

#include "core1.h"
#include "platform.h"

namespace RP2350
{

template <class Core0App, class Core1App> void app(bool default_io = true)
{
    platform_init(default_io);
    launch_core1([]() { Core1App app1; });
    Core0App app0;
}

}; // namespace RP2350
