#include "PioWriter.h"

namespace RP2350
{

uint8_t PioProgramWriter::write_instr(pio_instr_t data)
{
    auto curr_pc = pc;
    instance->INSTR_MEM[curr_pc] = data;
    pc++;
    return curr_pc;
}

} // namespace RP2350
