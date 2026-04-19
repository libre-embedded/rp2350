#include "crt0/rvcsr.h"
#include "hazard3.h"
#include <cstdint>

/*
 * Note the mip.mtip is also available as SIO_IRQ_MTIMECMP, and this may be a
 * better option, because it plays nicely with interrupt preemption.
 */
extern "C" void isr_riscv_machine_timer(void) __attribute__((interrupt));
extern "C" void isr_riscv_machine_timer(void)
{
    /* Clear interrupt enable. */
    riscv_clear_csr(mie, RVCSR_MIE_MTIE_BITS);
}

/*
 * SIO->RISCV_SOFTIRQ, MIE.MSIE, MIP.MSIP
 */
extern "C" void isr_riscv_machine_soft_irq(void) __attribute__((interrupt));
extern "C" void isr_riscv_machine_soft_irq(void)
{
    // need to split this into core0/core1 handlers (std function)
    /* system call not yet implemented */
    asm volatile("ebreak");
    while (1)
    {
        ;
    }
}
