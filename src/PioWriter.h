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

    void write_led_program(uint8_t &base, uint8_t &wrap);

  protected:
    uint8_t pc;
    volatile pio *instance;
};

} // namespace RP2350
