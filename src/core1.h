#pragma once

#include "generated/ifgen/common.h"
#include <cstddef>
#include <functional>
#include <stdint.h>

namespace RP2350
{

void reset_core1(void);
using Core1Main = std::function<void(void)>;
void launch_core1(Core1Main main);

} // namespace RP2350
