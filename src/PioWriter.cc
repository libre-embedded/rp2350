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

void PioProgramWriter::write_led_program(uint8_t &base, uint8_t &wrap)
{
    static constexpr uint8_t T1 = 3u;
    static constexpr uint8_t T2 = 2u;
    static constexpr uint8_t T3 = 5u;

    base = write_instr(Pio::out<1, Pio::OutDst::X, T3 - 1>());
    write_instr(
        Pio::jmp<Pio::JmpOp::NOT_X, ((1u << 4u) | (T1 - 1))>(base + 3));
    write_instr(Pio::jmp<Pio::JmpOp::ALWAYS, ((1u << 4u) | (T2 - 1))>(base));
    wrap = write_instr(Pio::nop<T2 - 1>());
}

} // namespace RP2350
