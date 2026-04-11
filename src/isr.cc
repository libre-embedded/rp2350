#include "crt0/rvcsr.h"
#include "hazard3.h"

extern "C" void isr_riscv_machine_timer(void)
    __attribute__((section(".data"), interrupt));
extern "C" void isr_riscv_machine_timer(void)
{
    /* Clear interrupt enable. */
    riscv_clear_csr(mie, RVCSR_MIE_MTIE_BITS);
}
