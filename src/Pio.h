#pragma once

#include <cstdint>
#include <utility>

namespace RP2350
{

using pio_instr_t = uint16_t;

#define PIO_SIDE_SET(val) ((val & 0x1fu) << 8u)
#define PIO_COND_SRC_DST(op) (std::to_underlying(op) << 5u)
#define PIO_ADDR_IND_DAT(val) (val & 0x1fu)
#define PIO_OPCODE(op) (std::to_underlying(op) << 13u)

struct Pio
{
    enum class OpCode : uint8_t
    {
        JMP,
        WAIT = 1,
        IN = 2,
        OUT = 3,
        PUSH_PULL = 4,
        MOV = 5,
        IRQ = 6,
        SET = 7,
    };

    enum class JmpOp : uint8_t
    {
        ALWAYS,
        NOT_X = 1,
        X_MINUS = 2,
        NOT_Y = 3,
        Y_MINUS = 4,
        X_NE_Y = 5,
        PIN = 6,
        NOT_OSRE = 7,
    };
    template <JmpOp op = JmpOp::ALWAYS, uint8_t delay_side_set = 0>
    static inline pio_instr_t jmp(uint8_t addr)
    {
        return PIO_OPCODE(OpCode::JMP) | PIO_SIDE_SET(delay_side_set) |
               PIO_COND_SRC_DST(op) | PIO_ADDR_IND_DAT(addr);
    }

    enum class WaitSrc : uint8_t
    {
        GPIO,
        PIN = 1,
        IRQ = 2,
        JMPPIN = 3,
    };
    template <WaitSrc src, bool polarity, uint8_t index,
              uint8_t delay_side_set = 0>
    static inline pio_instr_t wait(void)
    {
        return PIO_OPCODE(OpCode::WAIT) | PIO_SIDE_SET(delay_side_set) |
               ((polarity ? 1u : 0u) << 7u) | (std::to_underlying(src) << 5u) |
               PIO_ADDR_IND_DAT(index);
    }

    enum class InSrc : uint8_t
    {
        PINS,
        X = 1,
        Y = 2,
        ZERO = 3,
        ISR = 6,
        OSR = 7,
    };
    template <InSrc src, uint8_t bit_count, uint8_t delay_side_set = 0>
    static inline pio_instr_t in(void)
    {
        return PIO_OPCODE(OpCode::IN) | PIO_SIDE_SET(delay_side_set) |
               PIO_COND_SRC_DST(src) | PIO_ADDR_IND_DAT(bit_count);
    }

    enum class OutDst : uint8_t
    {
        PINS,
        X = 1,
        Y = 2,
        DISCARD = 3,
        PINDIRS = 4,
        PC = 5,
        ISR = 6,
        EXEC = 7,
    };
    template <uint8_t bit_count, OutDst dst, uint8_t delay_side_set = 0>
    static inline pio_instr_t out(void)
    {
        return PIO_OPCODE(OpCode::OUT) | PIO_SIDE_SET(delay_side_set) |
               PIO_COND_SRC_DST(dst) | PIO_ADDR_IND_DAT(bit_count);
    }

    template <uint8_t delay_side_set = 0, bool if_full = true,
              bool block = true>
    static inline pio_instr_t push(void)
    {
        return PIO_OPCODE(OpCode::PUSH_PULL) | PIO_SIDE_SET(delay_side_set) |
               ((if_full ? 1u : 0u) << 6u) | ((block ? 1u : 0u) << 5u);
    }

    template <uint8_t delay_side_set = 0, bool use_index = false,
              uint8_t index = 0>
    static inline pio_instr_t mov_to_rx(void)
    {
        return PIO_OPCODE(OpCode::PUSH_PULL) | PIO_SIDE_SET(delay_side_set) |
               (1u << 4u) | ((use_index ? 1u : 0u) << 3u) | (index & 0b111u);
    }

    template <uint8_t delay_side_set = 0, bool if_empty = true,
              bool block = true>
    static inline pio_instr_t pull(void)
    {
        return PIO_OPCODE(OpCode::PUSH_PULL) | PIO_SIDE_SET(delay_side_set) |
               (1u << 7u) | ((if_empty ? 1u : 0u) << 6u) |
               ((block ? 1u : 0u) << 5u);
    }

    template <uint8_t delay_side_set = 0, bool use_index = false,
              uint8_t index = 0>
    static inline pio_instr_t mov_from_rx(void)
    {
        return PIO_OPCODE(OpCode::PUSH_PULL) | PIO_SIDE_SET(delay_side_set) |
               (1u << 7u) | (1u << 4u) | ((use_index ? 1u : 0u) << 3u) |
               (index & 0b111u);
    }

    enum class MovDst : uint8_t
    {
        PINS,
        X = 1,
        Y = 2,
        PINDIRS = 3,
        EXEC = 4,
        PC = 5,
        ISR = 6,
        OSR = 7,
    };
    enum class MovOp : uint8_t
    {
        NONE,
        INVERT = 1,
        BIT_REVERSE = 2,
    };
    enum class MovSrc : uint8_t
    {
        PINS,
        X = 1,
        Y = 2,
        ZERO = 3,
        STATUS = 5,
        ISR = 6,
        OSR = 7,
    };
    template <MovSrc src, MovDst dst, uint8_t delay_side_set = 0,
              MovOp op = MovOp::NONE>
    static inline pio_instr_t mov(void)
    {
        return PIO_OPCODE(OpCode::MOV) | PIO_SIDE_SET(delay_side_set) |
               PIO_COND_SRC_DST(dst) | (std::to_underlying(op) << 3u) |
               std::to_underlying(src);
    }

    template <uint8_t delay_side_set = 0> static inline pio_instr_t nop(void)
    {
        return Pio::mov<MovSrc::Y, MovDst::Y, delay_side_set>();
    }

    enum class IdxMode : uint8_t
    {
        LSB,
        PREV = 1,
        REL = 2,
        NEXT = 3,
    };
    template <bool clear, bool wait, uint8_t index,
              IdxMode mode = IdxMode::LSB, uint8_t delay_side_set = 0>
    static inline pio_instr_t irq(void)
    {
        return PIO_OPCODE(OpCode::IRQ) | PIO_SIDE_SET(delay_side_set) |
               ((clear ? 1u : 0u) << 6u) | ((wait ? 1u : 0u) << 5u) |
               (std::to_underlying(mode) << 3u) |
               (PIO_ADDR_IND_DAT(index) & 0b111u);
    }

    enum class SetDst : uint8_t
    {
        PINS,
        X = 1,
        Y = 2,
        PINDIRS = 4,
    };
    template <SetDst dst, uint8_t data, uint8_t delay_side_set = 0>
    static inline pio_instr_t set(void)
    {
        return PIO_OPCODE(OpCode::SET) | PIO_SIDE_SET(delay_side_set) |
               PIO_COND_SRC_DST(dst) | PIO_ADDR_IND_DAT(data);
    }
};

}; // namespace RP2350
