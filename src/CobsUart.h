#pragma once

#include "DmaChannel.h"
#include "Interrupts.h"
#include "coral/buffer/cobs/Decoder.h"
#include "coral/buffer/cobs/Encoder.h"
#include "coral/logging/LogInterface.h"
#include "hal-rp2350/generated/structs/io_bank.h"
#include "hal-rp2350/generated/structs/pads_bank.h"
#include "hal-rp2xxx/generated/structs/uart.h"

namespace RP2350
{

template <uint8_t _core>
struct CobsUart : public Coral::LogInterface<CobsUart<_core>>
{
    static constexpr uint8_t dma_channel_offset =
        (num_dma_channels / 2) * _core;

    using TxDma = DmaChannel<dma_channel_offset, _core>;
    using RxDma = DmaChannel<dma_channel_offset + 1, _core>;
    using TxBuffer = TxDma::template TxBuffer<>;
    using RxBuffer = RxDma::template RxBuffer<>;
    using LogBuffer = Coral::CircularBuffer<TxBuffer::Depth, char>;

    using Decoder = Coral::Cobs::MessageDecoder<RxBuffer::Depth, char>;

    TxBuffer tx;
    RxBuffer rx;
    Decoder decoder;
    Coral::Cobs::MessageEncoder encoder;
    LogBuffer log_buffer;
    volatile bool rx_pending;

    static inline volatile uint32_t *dma_status(void)
    {
        return &DMA->INT[_core].S;
    }

    inline void poll_tx_interrupt(void)
    {
        auto *stat = TxDma::tx_status();
        if (*stat & TxDma::mask)
        {
            tx.pop_n(nullptr, TxDma::debug()->TCR);
            *stat |= TxDma::mask;
            poll_tx_raw();
        }
    }

    inline void poll_rx_interrupt(void)
    {
        auto *stat = RxDma::rx_status();
        if (*stat & RxDma::mask)
        {
            rx.push_n(nullptr, RxDma::debug()->TCR, true);
            rx_pending = false;
            *stat |= RxDma::mask;
            poll_rx_raw();
        }
    }

    inline void poll_rx_raw(void)
    {
        auto *ctl = RxDma::control();
        if (!rx_pending and !rx.full() and !ctl->get_CTRL_TRIG_BUSY())
        {
            ctl->AL1_TRANS_COUNT_TRIG = 1;
            rx_pending = true;
        }
    }

    inline void poll_tx_raw(void)
    {
        auto count = tx.state.data_available();
        auto *ctl = TxDma::control();
        if (count and !ctl->get_CTRL_TRIG_BUSY())
        {
            ctl->AL1_TRANS_COUNT_TRIG = count;
        }
    }

    inline void poll_tx(void)
    {
        typename TxDma::TxLock lock;
        poll_tx_raw();
    }

    inline void flush_tx(void)
    {
        while (!tx.empty())
        {
            poll_tx();
        }

        auto *ctl = TxDma::control();
        while (ctl->get_CTRL_TRIG_BUSY())
        {
            ;
        }
    }

    inline void poll(void)
    {
        /* Check Transmit. */
        poll_tx();

        /* Check receive. */
        {
            typename RxDma::RxLock lock;
            poll_rx_raw();
        }

        decoder.dispatch(rx);
    }

    static inline void uart_isr(volatile RP2XXX::uart *instance)
    {
        uint8_t data;
        while (!instance->get_UARTFR_RXFE())
        {
            data = instance->get_UARTDR_DATA();
        }
        (void)data;
        instance->UARTICR = instance->UARTMIS;
    }

    static constexpr std::size_t prefix_length = sizeof(struct_id_t) + 3;

    inline void initialize(void)
    {
        tx.clear();
        rx.clear();
        log_buffer.reset();
        rx_pending = false;

        /* Custom message header. */
        log_buffer.template write<default_endian>(struct_id_t());
        log_buffer.template write<default_endian, uint8_t>(48 + _core);
        log_buffer.template write<default_endian>('|');
        log_buffer.template write<default_endian>(' ');

        auto &interrupts = Interrupts::singleton();

        if (_core)
        {
            IO_BANK->set_GPIO4_CTRL_FUNCSEL(
                IO_BANK_GPIO4_CTRL_FUNCSEL::uart1_tx);
            PADS_BANK->clear_GPIO_ISO(4);
            IO_BANK->set_GPIO5_CTRL_FUNCSEL(
                IO_BANK_GPIO5_CTRL_FUNCSEL::uart1_rx);
            PADS_BANK->clear_GPIO_ISO(5);
            interrupts.set_handler([]() { uart_isr(RP2XXX::UART1_2350); },
                                   Interrupts::IRQ::UART1);
        }
        else
        {
            IO_BANK->set_GPIO0_CTRL_FUNCSEL(
                IO_BANK_GPIO0_CTRL_FUNCSEL::uart0_tx);
            PADS_BANK->clear_GPIO_ISO(0);
            IO_BANK->set_GPIO1_CTRL_FUNCSEL(
                IO_BANK_GPIO1_CTRL_FUNCSEL::uart0_rx);
            PADS_BANK->clear_GPIO_ISO(1);
            interrupts.set_handler([]() { uart_isr(RP2XXX::UART0_2350); },
                                   Interrupts::IRQ::UART0);
        }

        /* DMA handlers. */
        interrupts.set_handler([this]() { poll_tx_interrupt(); },
                               _core ? Interrupts::IRQ::DMA_1
                                     : Interrupts::IRQ::DMA_0);
        interrupts.set_handler([this]() { poll_rx_interrupt(); },
                               _core ? Interrupts::IRQ::DMA_3
                                     : Interrupts::IRQ::DMA_2);

        auto *instance = _core ? RP2XXX::UART1_2350 : RP2XXX::UART0_2350;
        instance->set_UARTIBRD(3); // 3mbaud?
        instance->set_UARTFBRD(0);

        instance->set_UARTLCR_H(false, false, false, false, true, 3, false);
        instance->set_UARTCR(true, false, false, false, true, true, false,
                             false, false, false, false, false);
        instance->set_UARTDMACR(true, true, true);
        instance->set_UARTIMSC(false, false, false, false, false, false, false,
                               true, true, true, true);

        TxDma::configure_uart_tx(tx);
        RxDma::configure_uart_rx(rx);

        TxDma::enable_tx_interrupt();
        RxDma::enable_rx_interrupt();
    }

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
};

} // namespace RP2350
