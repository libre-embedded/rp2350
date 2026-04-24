#pragma once

#include "coral/ContextLock.h"
#include "coral/buffer/PcBuffer.h"
#include "hal-rp2350/generated/structs/dma.h"
#include "hal-rp2xxx/generated/structs/uart.h"

namespace RP2350
{

/* 12.6.1 */
static constexpr uint8_t num_dma_channels = 16;

template <uint8_t _index, uint8_t _core, uint8_t default_dma_depth = 8>
struct DmaChannel
{
    /* Split DMA channel ownership by core. */
    static_assert(_index < (num_dma_channels / 2));
    static constexpr auto index =
        _core ? _index + (num_dma_channels / 2) : _index;

    static_assert(index < num_dma_channels);
    static constexpr uint32_t mask = 1u << index;

    static inline volatile dma_control *control(void)
    {
        return &DMA->CONTROL[index];
    }

    static inline volatile dma_debug *debug(void)
    {
        return &DMA->DEBUG[index];
    }

    static inline void enable_tx_interrupt(void)
    {
        DMA->INT[_core].E |= mask;
    }

    static inline volatile uint32_t *tx_status(void)
    {
        return &DMA->INT[_core].S;
    }

    class TxLock : public Coral::ContextLock<TxLock>
    {
      public:
        inline void lock(void)
        {
            DMA->INT[_core].E &= ~mask;
        }

        inline void unlock(void)
        {
            enable_tx_interrupt();
        }
    };

    static inline void enable_rx_interrupt(void)
    {
        DMA->INT[_core + 2].E |= mask;
    }

    static inline volatile uint32_t *rx_status(void)
    {
        return &DMA->INT[_core + 2].S;
    }

    class RxLock : public Coral::ContextLock<RxLock>
    {
      public:
        inline void lock(void)
        {
            DMA->INT[_core + 2].E &= ~mask;
        }

        inline void unlock(void)
        {
            enable_rx_interrupt();
        }
    };

    /* Data buffers. */
    template <uint8_t num_bits = default_dma_depth>
    using TxBuffer =
        Coral::PcBuffer<1u << num_bits, char, 1u << num_bits, TxLock>;
    template <uint8_t num_bits = default_dma_depth>
    using RxBuffer =
        Coral::PcBuffer<1u << num_bits, char, 1u << num_bits, RxLock>;

    template <uint8_t num_bits = default_dma_depth>
    static inline void configure_uart_tx(TxBuffer<num_bits> &tx)
    {
        auto *ctl = control();

        /* Set control-register parameters. */
        ctl->set_AL1_CTRL(
            true /* EN */, false /* HIGH_PRIORITY */, DMA_DATA_SIZE::BYTE,
            true /* INCR_READ */, false /* INCR_READ_REV */,
            false /* INCR_WRITE */, false /* INCR_WRITE_REV */,
            num_bits /* RING_SIZE */, false /* RING_SEL */,
            index /* CHAIN_TO */,
            _core ? DMA_TREQ_SEL::UART1_TX : DMA_TREQ_SEL::UART0_TX,
            false /* IRQ_QUIET */, false /* BSWAP */, false /* SNIFF_EN */,
            false /* WRITE_ERROR */, false /* READ_ERROR */);

        /* Set source and destination addresses. */
        ctl->READ_ADDR = reinterpret_cast<decltype(ctl->READ_ADDR)>(tx.head());
        ctl->WRITE_ADDR = reinterpret_cast<decltype(ctl->WRITE_ADDR)>(
            &(_core ? RP2XXX::UART1_2350 : RP2XXX::UART0_2350)->UARTDR);
    }

    template <uint8_t num_bits = default_dma_depth>
    static inline void configure_uart_rx(RxBuffer<num_bits> &rx)
    {
        auto *ctl = control();

        /* Set control-register parameters. */
        ctl->set_AL1_CTRL(
            true /* EN */, true /* HIGH_PRIORITY */, DMA_DATA_SIZE::BYTE,
            false /* INCR_READ */, false /* INCR_READ_REV */,
            true /* INCR_WRITE */, false /* INCR_WRITE_REV */,
            num_bits /* RING_SIZE */, true /* RING_SEL */,
            index /* CHAIN_TO */,
            _core ? DMA_TREQ_SEL::UART1_RX : DMA_TREQ_SEL::UART0_RX,
            false /* IRQ_QUIET */, false /* BSWAP */, false /* SNIFF_EN */,
            false /* WRITE_ERROR */, false /* READ_ERROR */);

        /* Set source and destination addresses. */
        ctl->READ_ADDR = reinterpret_cast<decltype(ctl->READ_ADDR)>(
            &(_core ? RP2XXX::UART1_2350 : RP2XXX::UART0_2350)->UARTDR);
        ctl->WRITE_ADDR =
            reinterpret_cast<decltype(ctl->WRITE_ADDR)>(rx.head());
    }
};

} // namespace RP2350
