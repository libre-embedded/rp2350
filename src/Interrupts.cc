#include "Interrupts.h"
#include "hazard3.h"
#include <utility>

namespace RP2350
{

#define meiea 0xbe0
#define meifa 0xbe2
#define meipra 0xbe3

static inline void set_isr_enable(Interrupts::IRQ irq, bool enable)
{
    auto raw = std::to_underlying(irq);
    uint32_t value = ((1u << (raw % 16u)) << 16u) | (raw / 16u);
    if (enable)
    {
        riscv_set_csr(meiea, value);
    }
    else
    {
        riscv_clear_csr(meiea, value);
    }
}

static inline void set_isr_priority(Interrupts::IRQ irq, uint8_t priority)
{
    auto raw = std::to_underlying(irq);

    uint8_t index = raw / 4u;
    uint8_t windex = raw % 4u;
    uint32_t priorty_mask = (0xf << windex) << 16u;

    /* Clear priority bits. */
    riscv_clear_csr(meipra, priorty_mask | index);

    /* Set priority bits. */
    if (priority)
    {
        priority <<= windex;
        riscv_set_csr(meipra, ((priority << 16u) & priorty_mask) | index);
    }
}

static inline void set_isr_params(Interrupts::IRQ irq, bool enable = true,
                                  uint8_t priority = 0)
{
    set_isr_priority(irq, priority);
    set_isr_enable(irq, enable);
}

void Interrupts::set_handler(InterruptHandler handler, IRQ irq, bool enable,
                             uint8_t priority)
{
    handlers[std::to_underlying(irq)] = handler;
    set_isr_params(irq, enable, priority);
}

void Interrupts::set_core_sw_handler(InterruptHandler handler)
{
    if (riscv_read_csr(mhartid))
    {
        core1_handler = handler;
    }
    else
    {
        core0_handler = handler;
    }
}

static Interrupts inst;
Interrupts &Interrupts::singleton()
{
    return inst;
}

typedef void (*irq_handler_t)(void);
extern "C" irq_handler_t __soft_vector_table[Interrupts::num_irqs];
static void set_raw_handler(irq_handler_t handler, Interrupts::IRQ irq)
{
    __soft_vector_table[std::to_underlying(irq)] = handler;
    set_isr_params(irq, false, 0);
}

static void default_handler(void)
{
    asm volatile("ebreak");
    while (1)
    {
        ;
    }
}

void Interrupts::timer0_0(void)
{
    inst.handlers[std::to_underlying(Interrupts::IRQ::TIMER0_0)]();
}
void Interrupts::timer0_1(void)
{
    inst.handlers[std::to_underlying(Interrupts::IRQ::TIMER0_1)]();
}
void Interrupts::timer0_2(void)
{
    inst.handlers[std::to_underlying(Interrupts::IRQ::TIMER0_2)]();
}
void Interrupts::timer0_3(void)
{
    inst.handlers[std::to_underlying(Interrupts::IRQ::TIMER0_3)]();
}
void Interrupts::timer1_0(void)
{
    inst.handlers[std::to_underlying(Interrupts::IRQ::TIMER1_0)]();
}
void Interrupts::timer1_1(void)
{
    inst.handlers[std::to_underlying(Interrupts::IRQ::TIMER1_1)]();
}
void Interrupts::timer1_2(void)
{
    inst.handlers[std::to_underlying(Interrupts::IRQ::TIMER1_2)]();
}
void Interrupts::timer1_3(void)
{
    inst.handlers[std::to_underlying(Interrupts::IRQ::TIMER1_3)]();
}
void Interrupts::pwm_wrap_0(void)
{
    inst.handlers[std::to_underlying(Interrupts::IRQ::PWM_WRAP_0)]();
}
void Interrupts::pwm_wrap_1(void)
{
    inst.handlers[std::to_underlying(Interrupts::IRQ::PWM_WRAP_1)]();
}
void Interrupts::dma_0(void)
{
    inst.handlers[std::to_underlying(Interrupts::IRQ::DMA_0)]();
}
void Interrupts::dma_1(void)
{
    inst.handlers[std::to_underlying(Interrupts::IRQ::DMA_1)]();
}
void Interrupts::dma_2(void)
{
    inst.handlers[std::to_underlying(Interrupts::IRQ::DMA_2)]();
}
void Interrupts::dma_3(void)
{
    inst.handlers[std::to_underlying(Interrupts::IRQ::DMA_3)]();
}
void Interrupts::usbctrl(void)
{
    inst.handlers[std::to_underlying(Interrupts::IRQ::USBCTRL)]();
}
void Interrupts::pio0_0(void)
{
    inst.handlers[std::to_underlying(Interrupts::IRQ::PIO0_0)]();
}
void Interrupts::pio0_1(void)
{
    inst.handlers[std::to_underlying(Interrupts::IRQ::PIO0_1)]();
}
void Interrupts::pio1_0(void)
{
    inst.handlers[std::to_underlying(Interrupts::IRQ::PIO1_0)]();
}
void Interrupts::pio1_1(void)
{
    inst.handlers[std::to_underlying(Interrupts::IRQ::PIO1_1)]();
}
void Interrupts::pio2_0(void)
{
    inst.handlers[std::to_underlying(Interrupts::IRQ::PIO2_0)]();
}
void Interrupts::pio2_1(void)
{
    inst.handlers[std::to_underlying(Interrupts::IRQ::PIO2_1)]();
}
void Interrupts::io_bank0(void)
{
    inst.handlers[std::to_underlying(Interrupts::IRQ::IO_BANK0)]();
}
void Interrupts::io_bank0_ns(void)
{
    inst.handlers[std::to_underlying(Interrupts::IRQ::IO_BANK0_NS)]();
}
void Interrupts::io_qspi(void)
{
    inst.handlers[std::to_underlying(Interrupts::IRQ::IO_QSPI)]();
}
void Interrupts::io_qspi_ns(void)
{
    inst.handlers[std::to_underlying(Interrupts::IRQ::IO_QSPI_NS)]();
}
void Interrupts::sio_fifo(void)
{
    inst.handlers[std::to_underlying(Interrupts::IRQ::SIO_FIFO)]();
}
void Interrupts::sio_bell(void)
{
    inst.handlers[std::to_underlying(Interrupts::IRQ::SIO_BELL)]();
}
void Interrupts::sio_fifo_ns(void)
{
    inst.handlers[std::to_underlying(Interrupts::IRQ::SIO_FIFO_NS)]();
}
void Interrupts::sio_bell_ns(void)
{
    inst.handlers[std::to_underlying(Interrupts::IRQ::SIO_BELL_NS)]();
}
void Interrupts::sio_mtimecmp(void)
{
    inst.handlers[std::to_underlying(Interrupts::IRQ::SIO_MTIMECMP)]();
}
void Interrupts::clocks(void)
{
    inst.handlers[std::to_underlying(Interrupts::IRQ::CLOCKS)]();
}
void Interrupts::spi0(void)
{
    inst.handlers[std::to_underlying(Interrupts::IRQ::SPI0)]();
}
void Interrupts::spi1(void)
{
    inst.handlers[std::to_underlying(Interrupts::IRQ::SPI1)]();
}
void Interrupts::uart0(void)
{
    inst.handlers[std::to_underlying(Interrupts::IRQ::UART0)]();
}
void Interrupts::uart1(void)
{
    inst.handlers[std::to_underlying(Interrupts::IRQ::UART1)]();
}
void Interrupts::adc_fifo(void)
{
    inst.handlers[std::to_underlying(Interrupts::IRQ::ADC_FIFO)]();
}
void Interrupts::i2c0(void)
{
    inst.handlers[std::to_underlying(Interrupts::IRQ::I2C0)]();
}
void Interrupts::i2c1(void)
{
    inst.handlers[std::to_underlying(Interrupts::IRQ::I2C1)]();
}
void Interrupts::otp(void)
{
    inst.handlers[std::to_underlying(Interrupts::IRQ::OTP)]();
}
void Interrupts::trng(void)
{
    inst.handlers[std::to_underlying(Interrupts::IRQ::TRNG)]();
}
void Interrupts::proc0_cti(void)
{
    inst.handlers[std::to_underlying(Interrupts::IRQ::PROC0_CTI)]();
}
void Interrupts::proc1_cti(void)
{
    inst.handlers[std::to_underlying(Interrupts::IRQ::PROC1_CTI)]();
}
void Interrupts::pll_sys(void)
{
    inst.handlers[std::to_underlying(Interrupts::IRQ::PLL_SYS)]();
}
void Interrupts::pll_usb(void)
{
    inst.handlers[std::to_underlying(Interrupts::IRQ::PLL_USB)]();
}
void Interrupts::powman_pow(void)
{
    inst.handlers[std::to_underlying(Interrupts::IRQ::POWMAN_POW)]();
}
void Interrupts::powman_timer(void)
{
    inst.handlers[std::to_underlying(Interrupts::IRQ::POWMAN_TIMER)]();
}
void Interrupts::spare_0(void)
{
    inst.handlers[std::to_underlying(Interrupts::IRQ::SPARE_0)]();
}
void Interrupts::spare_1(void)
{
    inst.handlers[std::to_underlying(Interrupts::IRQ::SPARE_1)]();
}
void Interrupts::spare_2(void)
{
    inst.handlers[std::to_underlying(Interrupts::IRQ::SPARE_2)]();
}
void Interrupts::spare_3(void)
{
    inst.handlers[std::to_underlying(Interrupts::IRQ::SPARE_3)]();
}
void Interrupts::spare_4(void)
{
    inst.handlers[std::to_underlying(Interrupts::IRQ::SPARE_4)]();
}
void Interrupts::spare_5(void)
{
    inst.handlers[std::to_underlying(Interrupts::IRQ::SPARE_5)]();
}

Interrupts::Interrupts()
{
    for (uint8_t i = 0u; i < num_irqs; i++)
    {
        handlers[i] = default_handler;
    }
    set_raw_handler(timer0_0, IRQ::TIMER0_0);
    set_raw_handler(timer0_1, IRQ::TIMER0_1);
    set_raw_handler(timer0_2, IRQ::TIMER0_2);
    set_raw_handler(timer0_3, IRQ::TIMER0_3);
    set_raw_handler(timer1_0, IRQ::TIMER1_0);
    set_raw_handler(timer1_1, IRQ::TIMER1_1);
    set_raw_handler(timer1_2, IRQ::TIMER1_2);
    set_raw_handler(timer1_3, IRQ::TIMER1_3);
    set_raw_handler(pwm_wrap_0, IRQ::PWM_WRAP_0);
    set_raw_handler(pwm_wrap_1, IRQ::PWM_WRAP_1);
    set_raw_handler(dma_0, IRQ::DMA_0);
    set_raw_handler(dma_1, IRQ::DMA_1);
    set_raw_handler(dma_2, IRQ::DMA_2);
    set_raw_handler(dma_3, IRQ::DMA_3);
    set_raw_handler(usbctrl, IRQ::USBCTRL);
    set_raw_handler(pio0_0, IRQ::PIO0_0);
    set_raw_handler(pio0_1, IRQ::PIO0_1);
    set_raw_handler(pio1_0, IRQ::PIO1_0);
    set_raw_handler(pio1_1, IRQ::PIO1_1);
    set_raw_handler(pio2_0, IRQ::PIO2_0);
    set_raw_handler(pio2_1, IRQ::PIO2_1);
    set_raw_handler(io_bank0, IRQ::IO_BANK0);
    set_raw_handler(io_bank0_ns, IRQ::IO_BANK0_NS);
    set_raw_handler(io_qspi, IRQ::IO_QSPI);
    set_raw_handler(io_qspi_ns, IRQ::IO_QSPI_NS);
    set_raw_handler(sio_fifo, IRQ::SIO_FIFO);
    set_raw_handler(sio_bell, IRQ::SIO_BELL);
    set_raw_handler(sio_fifo_ns, IRQ::SIO_FIFO_NS);
    set_raw_handler(sio_bell_ns, IRQ::SIO_BELL_NS);
    set_raw_handler(sio_mtimecmp, IRQ::SIO_MTIMECMP);
    set_raw_handler(clocks, IRQ::CLOCKS);
    set_raw_handler(spi0, IRQ::SPI0);
    set_raw_handler(spi1, IRQ::SPI1);
    set_raw_handler(uart0, IRQ::UART0);
    set_raw_handler(uart1, IRQ::UART1);
    set_raw_handler(adc_fifo, IRQ::ADC_FIFO);
    set_raw_handler(i2c0, IRQ::I2C0);
    set_raw_handler(i2c1, IRQ::I2C1);
    set_raw_handler(otp, IRQ::OTP);
    set_raw_handler(trng, IRQ::TRNG);
    set_raw_handler(proc0_cti, IRQ::PROC0_CTI);
    set_raw_handler(proc1_cti, IRQ::PROC1_CTI);
    set_raw_handler(pll_sys, IRQ::PLL_SYS);
    set_raw_handler(pll_usb, IRQ::PLL_USB);
    set_raw_handler(powman_pow, IRQ::POWMAN_POW);
    set_raw_handler(powman_timer, IRQ::POWMAN_TIMER);
    set_raw_handler(spare_0, IRQ::SPARE_0);
    set_raw_handler(spare_1, IRQ::SPARE_1);
    set_raw_handler(spare_2, IRQ::SPARE_2);
    set_raw_handler(spare_3, IRQ::SPARE_3);
    set_raw_handler(spare_4, IRQ::SPARE_4);
    set_raw_handler(spare_5, IRQ::SPARE_5);
}

void Interrupts::set_isr_force(IRQ irq, bool force)
{
    auto raw = std::to_underlying(irq);
    uint32_t value = ((1u << (raw % 16u)) << 16u) | (raw / 16u);
    if (force)
    {
        riscv_set_csr(meifa, value);
    }
    else
    {
        riscv_clear_csr(meifa, value);
    }
}

} // namespace RP2350

/*
 * SIO->RISCV_SOFTIRQ, MIE.MSIE, MIP.MSIP
 */
extern "C" void isr_riscv_machine_soft_irq(void) __attribute__((interrupt));
extern "C" void isr_riscv_machine_soft_irq(void)
{
    if (riscv_read_csr(mhartid))
    {
        RP2350::inst.core1_handler();
    }
    else
    {
        RP2350::inst.core0_handler();
    }
}
