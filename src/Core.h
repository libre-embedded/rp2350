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

template <uint8_t _core> class Core : public Coral::LogInterface<Core<_core>>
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
        inline void app_loop(Core<_core> &core)
            requires(_core == 0)
        {
            core.uart.poll();

            if (core.uart.decoder.stats(
                    &core.receiver.mcu_decoder.buffer_bytes,
                    &core.receiver.mcu_decoder.dropped_bytes,
                    &core.receiver.mcu_decoder.message_count))
            {
                auto ctx = core.tx_data_buffer.context();
                ctx.template point<default_endian>(&core.receiver.mcu_decoder);
            }
        }

        inline void app_loop(Core<_core> &core)
            requires(_core == 1)
        {
            (void)core;
        }

        App()
        {
            auto &core = get_core<_core>();
            core.initialize();

            /* App initialization. */
            // constructor-based microsecond measurer
            auto tick = microseconds();
            static_cast<T *>(this)->initialize(tick, core);
            auto delta = microseconds() - tick;
            core.log("initialization: %lu.%06lus", (uint32_t)(delta / 1000000),
                     (uint32_t)(delta % 1000000));

            /* App loop. */
            while (true)
            {
                tick = microseconds();
                static_cast<T *>(this)->loop(tick, core);

                app_loop(core);
                core.dispatch_telemetry();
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
        requires(_core == 0)
    {
        initialize_shared();

        uart.initialize();

        /* Connect struct receiver. */
        uart.decoder.callback = [this](const Uart::Decoder::Array &message,
                                       std::size_t len) {
            receiver.handle_message<>((const std::byte *)message.data(), len);
        };

        /* Forward messages from core1. */
        peer.decoder.callback =
            [this](const Core<_core>::Sio::Decoder::Array &message,
                   std::size_t len) {
                uart.blocking_write((const char *)message.data(), len);
            };
    }

    inline void initialize(void)
        requires(_core == 1)
    {
        initialize_shared();
    }

    inline void initialize_shared(void)
    {
        peer.initialize();
        tx_data_buffer.clear();
        log_buffer.clear();

        /* Set up command handling. */
        receiver.non_struct = [this](const std::byte *data, std::size_t len) {
            command_buffer.push_n((char *)data, len);
            processor.poll();
            return len;
        };

        /* Forward command structs. */
        receiver.actionable_handler = [this](const Actionable &actionable) {
            tx_data_buffer.template point<default_endian>(&actionable);

            // forward to peer
        };

        processor.handler = [this](const char **words, std::size_t count) {
            // need an action struct that the cores can send each other
            // clean up rp2350 runtime

            if (!strcmp(words[0], "reset"))
            {
                // forward action to peer, then handle action self
                // constraint-based 'action handler'

                peer.flush_tx();
                this->log("Handling 'reset'.");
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
                this->log("Handling 'bootloader'.");
                uart.flush_tx();

                // signal core1 to shutdown app

                // todo - also flush sio
                // reset(true);
            }
            else
            {
                this->log("%u words", count);
                for (std::size_t i = 0; i < count; i++)
                {
                    this->log("[%u]%s", i, words[i]);
                }
            }
        };
    }

    Uart uart;
    Sio peer;
    StructReceiver receiver;
    CommandProcessor::Buffer command_buffer;
    CommandProcessor processor;

    static constexpr auto message_depth = 4;
    static constexpr auto buffer_depth = Uart::TxBuffer::Depth / message_depth;

    /* telemetry */
    Coral::MessageBuffer<buffer_depth, message_depth> tx_data_buffer;
    byte_array<buffer_depth> tx_data_raw;

    /* logging */
    Coral::MessageBuffer<buffer_depth, message_depth, char> log_buffer;
    char log_buffer_raw[buffer_depth];

    void vlog_impl(const char *fmt, va_list args)
    {
        auto ctx = log_buffer.context();

        /* Message header. */
        ctx.template custom_header<default_endian, struct_id_t>();
        // may eventually need custom-message multiplexing

        /* Core identifier. */
        log_buffer.template write<default_endian, uint8_t>(48 + core);
        log_buffer.template write<default_endian>('|');
        log_buffer.template write<default_endian>(' ');

        /* Message. */
        ctx.vlog_impl(fmt, args);
    }

  protected:
    inline void dispatch_telemetry(void)
    {
        std::size_t len;

        /* Telemetry points. */
        while (ToBool(tx_data_buffer.get_message(tx_data_raw.data(), len)))
        {
            handle_tlm_message(len);
        }

        /* Log messages. */
        while (ToBool(log_buffer.get_message(log_buffer_raw, len)))
        {
            handle_log_message(len);
        }
    }

    inline void handle_tlm_message(std::size_t len)
        requires(core == 0)
    {
        uart.blocking_write((const char *)tx_data_raw.data(), len);
    }
    inline void handle_log_message(std::size_t len)
        requires(core == 0)
    {
        uart.blocking_write(log_buffer_raw, len);
    }
    inline void handle_log_message(std::size_t len)
        requires(core == 1)
    {
        peer.blocking_write(log_buffer_raw, len);
    }
    inline void handle_tlm_message(std::size_t len)
        requires(core == 1)
    {
        peer.blocking_write((const char *)tx_data_raw.data(), len);
    }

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
