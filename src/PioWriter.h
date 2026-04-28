#pragma once

#include "Pio.h"
#include "hal-rp2350/generated/structs/pio.h"

namespace RP2350
{

class PioProgramWriter
{
  public:
    PioProgramWriter(volatile pio *_instance) : pc(0), instance(_instance)
    {
    }

    uint8_t write_instr(pio_instr_t data);

  protected:
    uint8_t pc;
    volatile pio *instance;
};

} // namespace RP2350
