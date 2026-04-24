#pragma once

#include <array>
#include <cstdint>
#include <functional>

namespace RP2350
{

class Interrupts
{
  public:
    Interrupts();
    static Interrupts &singleton(void);

    /* 3.2 */
    static constexpr auto num_irqs = 52u;
    enum class IRQ : uint8_t
    {
        TIMER0_0 = 0,
        TIMER0_1 = 1,
        TIMER0_2 = 2,
        TIMER0_3 = 3,
        TIMER1_0 = 4,
        TIMER1_1 = 5,
        TIMER1_2 = 6,
        TIMER1_3 = 7,
        PWM_WRAP_0 = 8,
        PWM_WRAP_1 = 9,
        DMA_0 = 10,
        DMA_1 = 11,
        DMA_2 = 12,
        DMA_3 = 13,
        USBCTRL = 14,
        PIO0_0 = 15,
        PIO0_1 = 16,
        PIO1_0 = 17,
        PIO1_1 = 18,
        PIO2_0 = 19,
        PIO2_1 = 20,
        IO_BANK0 = 21,
        IO_BANK0_NS = 22,
        IO_QSPI = 23,
        IO_QSPI_NS = 24,
        SIO_FIFO = 25,
        SIO_BELL = 26,
        SIO_FIFO_NS = 27,
        SIO_BELL_NS = 28,
        SIO_MTIMECMP = 29,
        CLOCKS = 30,
        SPI0 = 31,
        SPI1 = 32,
        UART0 = 33,
        UART1 = 34,
        ADC_FIFO = 35,
        I2C0 = 36,
        I2C1 = 37,
        OTP = 38,
        TRNG = 39,
        PROC0_CTI = 40,
        PROC1_CTI = 41,
        PLL_SYS = 42,
        PLL_USB = 43,
        POWMAN_POW = 44,
        POWMAN_TIMER = 45,
        SPARE_0 = 46,
        SPARE_1 = 47,
        SPARE_2 = 48,
        SPARE_3 = 49,
        SPARE_4 = 50,
        SPARE_5 = 51,
    };

    using InterruptHandler = std::function<void(void)>;

    void set_handler(InterruptHandler handler, IRQ irq, bool enable = true,
                     uint8_t priority = 0);

    void set_core_sw_handler(InterruptHandler handler);

    static void set_isr_force(IRQ irq, bool force);

    InterruptHandler core0_handler;
    InterruptHandler core1_handler;

  protected:
    std::array<InterruptHandler, num_irqs> handlers;

    static void timer0_0(void);
    static void timer0_1(void);
    static void timer0_2(void);
    static void timer0_3(void);
    static void timer1_0(void);
    static void timer1_1(void);
    static void timer1_2(void);
    static void timer1_3(void);
    static void pwm_wrap_0(void);
    static void pwm_wrap_1(void);
    static void dma_0(void);
    static void dma_1(void);
    static void dma_2(void);
    static void dma_3(void);
    static void usbctrl(void);
    static void pio0_0(void);
    static void pio0_1(void);
    static void pio1_0(void);
    static void pio1_1(void);
    static void pio2_0(void);
    static void pio2_1(void);
    static void io_bank0(void);
    static void io_bank0_ns(void);
    static void io_qspi(void);
    static void io_qspi_ns(void);
    static void sio_fifo(void);
    static void sio_bell(void);
    static void sio_fifo_ns(void);
    static void sio_bell_ns(void);
    static void sio_mtimecmp(void);
    static void clocks(void);
    static void spi0(void);
    static void spi1(void);
    static void uart0(void);
    static void uart1(void);
    static void adc_fifo(void);
    static void i2c0(void);
    static void i2c1(void);
    static void otp(void);
    static void trng(void);
    static void proc0_cti(void);
    static void proc1_cti(void);
    static void pll_sys(void);
    static void pll_usb(void);
    static void powman_pow(void);
    static void powman_timer(void);
    static void spare_0(void);
    static void spare_1(void);
    static void spare_2(void);
    static void spare_3(void);
    static void spare_4(void);
    static void spare_5(void);
};

} // namespace RP2350
