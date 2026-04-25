#pragma once

#include "Interrupts.h"
#include "coral/buffer/PcBuffer.h"
#include "coral/buffer/cobs/Decoder.h"
#include "coral/buffer/cobs/Encoder.h"
#include "crt0/rvcsr.h"
#include "hal-rp2350/generated/structs/sio.h"
#include "hazard3.h"

namespace RP2350
{

template <uint8_t _core, std::size_t depth> struct CobsSio
{
    using Buffer = Coral::PcBuffer<depth, uint8_t>;
    using Decoder = Coral::Cobs::MessageDecoder<depth, uint8_t>;

    inline void poll_tx(void)
    {
        uint8_t data;
        uint32_t written = 0;
        while (!tx.empty() and SIO->get_FIFO_ST_RDY())
        {
            tx.pop(data);
            SIO->FIFO_WR = data;
            written++;
        }

        if (written)
        {
            interrupt_peer();
        }
    }

    inline void flush_tx(void)
    {
        while (!tx.empty())
        {
            poll_tx();
        }
    }

    inline void interrupt_peer(void)
        requires(_core == 0)
    {
        SIO->RISCV_SOFTIRQ = 2u;
    }
    inline void interrupt_peer(void)
        requires(_core == 1)
    {
        SIO->RISCV_SOFTIRQ = 1u;
    }
    inline void clear_interrupt(void)
        requires(_core == 0)
    {
        SIO->RISCV_SOFTIRQ = 1u << 8u;
    }
    inline void clear_interrupt(void)
        requires(_core == 1)
    {
        SIO->RISCV_SOFTIRQ = 1u << 9u;
    }

    static inline void enable_sw_interrupt(void)
    {
        riscv_set_csr(mie, RVCSR_MIE_MSIE_BITS);
    }

    class SwInterruptLock : public Coral::ContextLock<SwInterruptLock>
    {
      public:
        inline void lock(void)
        {
            riscv_clear_csr(mie, RVCSR_MIE_MSIE_BITS);
        }

        inline void unlock(void)
        {
            enable_sw_interrupt();
        }
    };

    inline void poll_rx(void)
    {
        uint8_t data;
        while (!rx.full() and SIO->get_FIFO_ST_VLD())
        {
            data = SIO->FIFO_RD;
            rx.push(data);
        }
    }

    inline void poll(void)
    {
        poll_tx();

        /* Only rx buffer used in interrupt context. */
        {
            SwInterruptLock lock;
            poll_rx();
            decoder.dispatch(rx);
        }
    }

    inline void initialize(void)
    {
        tx.clear();
        rx.clear();

        /* Set up interrupt-driven communication. */
        Interrupts::singleton().set_core_sw_handler([this]() {
            poll_rx();
            clear_interrupt();
        });
        enable_sw_interrupt();
    }

    static constexpr std::size_t prefix_length = sizeof(struct_id_t) + 3;

    inline void blocking_write(const char *data, std::size_t len)
    {
        while (!encoder.stage(data, len))
        {
            poll_tx();
        }
        bool encoded = false;
        while (!encoded)
        {
            encoded = encoder.encode(tx);
            poll_tx();
        }
    }

    Buffer tx;
    Buffer rx;
    Decoder decoder;
    Coral::Cobs::MessageEncoder encoder;
};

} // namespace RP2350
