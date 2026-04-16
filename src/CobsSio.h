#pragma once

#include "coral/buffer/PcBuffer.h"
#include "coral/buffer/cobs/Decoder.h"
#include "coral/buffer/cobs/Encoder.h"
#include "coral/logging/LogInterface.h"
#include "hal-rp2350/generated/structs/sio.h"

namespace RP2350
{

template <std::size_t depth>
struct CobsSio : public Coral::LogInterface<CobsSio<depth>>
{
    using Buffer = Coral::PcBuffer<depth, uint8_t>;
    using LogBuffer = Coral::CircularBuffer<depth, char>;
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
            // signal interrupt to peer
        }
    }

    inline void poll(void)
    {
        poll_tx();

        uint8_t data;
        while (!rx.full() and SIO->get_FIFO_ST_VLD())
        {
            data = SIO->FIFO_RD;
            rx.push(data);
        }
        decoder.dispatch(rx);
    }

    inline void initialize(void)
    {
        tx.clear();
        rx.clear();
        log_buffer.reset();

        /* Custom message header. */
        log_buffer.template write<default_endian>(struct_id_t());
        log_buffer.template write<default_endian, uint8_t>(48 + SIO->CPUID);
        log_buffer.template write<default_endian>('|');
        log_buffer.template write<default_endian>(' ');

        // register interrupt handling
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

    void vlog_impl(const char *fmt, va_list args)
    {
        auto n = vsnprintf((char *)(log_buffer.head() + prefix_length),
                           LogBuffer::Depth - prefix_length, fmt, args);
        if (n > 0)
        {
            blocking_write(log_buffer.head(), n + prefix_length);
        }
    }

    Buffer tx;
    Buffer rx;
    LogBuffer log_buffer;
    Decoder decoder;
    Coral::Cobs::MessageEncoder encoder;
};

} // namespace RP2350
