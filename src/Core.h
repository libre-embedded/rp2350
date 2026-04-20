#pragma once

#include "CobsSio.h"
#include "CobsUart.h"
#include "Periodic.h"
#include "coral/buffer/MessageBuffer.h"
#include "coral/cli/StringCommandProcessor.h"
#include "crt0/rvcsr.h"
#include "generated/custom/struct_receiver.h"
#include "hal-rp2350/generated/structs/sio.h"
#include "hazard3.h"

namespace RP2350
{

template <uint8_t _core> struct Core;
Core<0> &get_core0(void);
Core<1> &get_core1(void);
template <uint8_t core>
Core<core> &get_core(void)
    requires(core == 0)
{
    return get_core0();
}
template <uint8_t core>
Core<core> &get_core(void)
    requires(core == 1)
{
    return get_core1();
}

template <uint8_t _core> class Core
{
    static_assert(_core < 2);

  public:
    static constexpr auto core = _core;

    using Uart = CobsUart<_core>;
    using Sio = CobsSio<_core, Uart::TxBuffer::Depth>;
    using CommandProcessor = Coral::StringCommandProcessor<128>;

    Core() : processor(command_buffer)
    {
    }
    template <class T> class App
    {
      public:
        App()
        {
            auto &core = get_core<_core>();
            core.initialize();

            auto &log = core.logger();

            /* App initialization. */
            // constructor-based microsecond measurer
            auto tick = microseconds();
            static_cast<T *>(this)->initialize(tick, core);
            auto delta = microseconds() - tick;
            log.log("initialization: %lu.%06lus", (uint32_t)(delta / 1000000),
                    (uint32_t)(delta % 1000000));

            /* App loop. */
            while (true)
            {
                if (core.uart.decoder.stats(
                        &core.receiver.mcu_decoder.buffer_bytes,
                        &core.receiver.mcu_decoder.dropped_bytes,
                        &core.receiver.mcu_decoder.message_count))
                {
                    {
                        auto ctx = core.tx_data_buffer.context();
                        ctx.template point<default_endian>(
                            &core.receiver.mcu_decoder);
                    }
                    std::size_t size;
                    core.tx_data_buffer.get_message(core.tx_data_raw.data(),
                                                    size);
                    while (!core.uart.encoder.stage(core.tx_data_raw.data(),
                                                    size))
                    {
                        core.uart.poll_tx();
                    }
                    bool encoded = false;
                    while (!encoded)
                    {
                        encoded = core.uart.encoder.encode(core.uart.tx);
                        core.uart.poll_tx();
                    }
                }

                tick = microseconds();
                static_cast<T *>(this)->loop(tick, core);

                core.uart.poll();
                core.peer.poll();
            }
        }
    };

    inline void sleep_us(us_tick_t count)
    {
        mtime_cmp(count);
        wait_for_timer_interrupt();
    }

    static inline us_tick_t microseconds(void)
    {
        uint32_t h0, l, h1;
        do
        {
            h0 = SIO->MTIMEH;
            l = SIO->MTIME;
            h1 = SIO->MTIMEH;
        } while (h0 != h1);
        return l | (us_tick_t)h1 << 32u;
    }

    inline void initialize(void)
    {
        uart.initialize();
        peer.initialize();
        tx_data_buffer.clear();

        /* Set up command handling. */
        receiver.non_struct = [this](const std::byte *data, std::size_t len) {
            command_buffer.push_n((char *)data, len);
            processor.poll();
            return len;
        };

        /* Connect struct receiver. */
        uart.decoder.callback = [this](const Uart::Decoder::Array &message,
                                       std::size_t len) {
            receiver.handle_message<>((const std::byte *)message.data(), len);
        };

        processor.handler = [this](const char **words, std::size_t count) {
            auto &log = logger();

            // need an action struct that the cores can send each other
            // clean up rp2350 runtime

            if (!strcmp(words[0], "reset"))
            {
                // forward action to peer, then handle action self
                // constraint-based 'action handler'

                peer.flush_tx();
                log.log("Handling 'reset'.");
                uart.flush_tx();

                // shutdown core1

                // signal core1 to shutdown app

                // todo - also flush sio
                // reset(false);
            }
            else if (!strcmp(words[0], "bootloader"))
            {
                // forward action to peer, then handle action self
                // constraint-based 'action handler'

                peer.flush_tx();
                log.log("Handling 'bootloader'.");
                uart.flush_tx();

                // signal core1 to shutdown app

                // todo - also flush sio
                // reset(true);
            }
            else
            {
                log.log("%u words", count);
                for (std::size_t i = 0; i < count; i++)
                {
                    log.log("[%u]%s", i, words[i]);
                }
            }
        };
    }

    Uart uart;
    Sio peer;
    StructReceiver receiver;
    CommandProcessor::Buffer command_buffer;
    CommandProcessor processor;

    /* telemetry */
    Coral::MessageBuffer<Uart::TxBuffer::Depth, 1> tx_data_buffer;
    byte_array<Uart::TxBuffer::Depth> tx_data_raw;

    inline Coral::LogInterface<Uart> &logger(void)
        requires(core == 0)
    {
        return uart;
    }
    inline Coral::LogInterface<Sio> &logger(void)
        requires(core == 1)
    {
        return peer;
    }

  protected:
    inline void wait_for_timer_interrupt(void)
    {
        /* Enable interrupt signal (cleared by handler). */
        riscv_set_csr(mie, RVCSR_MIE_MTIE_BITS);

        /* Wait for timer-interrupt-pending bit. */
        do
        {
            asm volatile("wfi");
        } while (!(riscv_read_csr(mip) & RVCSR_MIP_MTIP_BITS));
    }

    inline us_tick_t mtime_cmp(us_tick_t count)
    {
        auto current = microseconds();
        auto target = current + count;
        SIO->MTIMECMP = 0xffffffff;
        SIO->MTIMECMPH = target >> 32u;
        SIO->MTIMECMP = target & 0xffffffff;
        return current;
    }
};

} // namespace RP2350
