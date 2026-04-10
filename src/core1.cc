#include "core1.h"
#include "hal-rp2350/generated/structs/psm.h"
#include "hal-rp2350/generated/structs/sio.h"
#include "hazard3.h"

namespace RP2350
{

static inline void multicore_fifo_push_blocking(uint32_t data)
{
    while (!SIO->get_FIFO_ST_RDY())
    {
        ;
    }
    SIO->FIFO_WR = data;
    __hazard3_unblock();
}

static inline void multicore_fifo_drain(void)
{
    while (SIO->get_FIFO_ST_VLD())
    {
        (void)SIO->FIFO_RD;
    }
}

static inline uint32_t multicore_fifo_pop_blocking(void)
{
    while (!SIO->get_FIFO_ST_VLD())
    {
        __hazard3_block();
    }

    return SIO->FIFO_RD;
}

static void __attribute__((naked)) core1_trampoline(void)
{
    // Do not add function calls here, because we want to preserve the return
    // address pointing back to the bootrom launch routine.
    __asm volatile("lw a0, 0(sp)\n"    /* core1_wrapper's 'entry' */
                   "lw a1, 4(sp)\n"    /* core1_wrapper's 'stack_base' */
                   "lw a2, 8(sp)\n"    /* core1_wrapper */
                   "lw gp, 12(sp)\n"   /* initialize global pointer */
                   "addi sp, sp, 16\n" /* unwinds call stack */
                   "jr a2\n");
}

extern "C" void runtime_init_per_core_h3_irq_registers(void);
int core1_wrapper(int (*entry)(void), void *stack_base)
{
    /* Need to install stack protection. */
    (void)stack_base;
    runtime_init_per_core_h3_irq_registers();
    return (*entry)();
}

using stack_t = std::array<uint32_t, 8192 / sizeof(uint32_t)>;

static inline void multicore_launch_core1_raw(void (*entry)(void),
                                              stack_t &stack)
{
    /* Full descending stack. */
    uint32_t *stack_ptr = stack.data() + stack.size();

    /* Prepare call stack for 'core1_trampoline'. */
    stack_ptr -= 4;
    stack_ptr[0] = (uintptr_t)entry;
    stack_ptr[1] = (uintptr_t)stack.data();
    stack_ptr[2] = (uintptr_t)core1_wrapper;
    asm volatile("mv %0, gp" : "=r"(stack_ptr[3]));

    // Values to be sent in order over the FIFO from core 0 to core 1
    //
    // vector_table is value for VTOR register
    // sp is initial stack pointer (SP)
    // entry is the initial program counter (PC)
    const uint32_t cmd_sequence[] = {0, 0, 1,
                                     /* Share the vector table. */
                                     (uintptr_t)riscv_read_csr(mtvec),
                                     (uintptr_t)stack_ptr,
                                     (uintptr_t)core1_trampoline};

    uint32_t seq = 0;
    do
    {
        uint32_t cmd = cmd_sequence[seq];
        // Always drain the READ FIFO (from core 1) before sending a 0
        if (!cmd)
        {
            multicore_fifo_drain();
            __hazard3_unblock();
        }
        multicore_fifo_push_blocking(cmd);
        uint32_t response = multicore_fifo_pop_blocking();
        // Move to next state on correct response (echo-d value) otherwise
        // start over
        seq = cmd == response ? seq + 1 : 0;
    } while (seq < sizeof(cmd_sequence) / sizeof(cmd_sequence[0]));
}

void reset_core1(void)
{
    PSM->set_FRCE_OFF_PROC1();
    while (!PSM->get_FRCE_OFF_PROC1())
    {
        ;
    }
    PSM->clear_FRCE_OFF_PROC1();
    while (!PSM->get_DONE_PROC1())
    {
        ;
    }

    uint32_t value = multicore_fifo_pop_blocking();
    /* should be 0 */
    (void)value;
}

static Core1Main core1_function;

static void core1_main(void)
{
    core1_function();
}

static stack_t core1_stack;

void launch_core1(Core1Main main)
{
    core1_function = main;
    multicore_launch_core1_raw(core1_main, core1_stack);
}

} // namespace RP2350
