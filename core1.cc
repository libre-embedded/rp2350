#include "core1.h"
#include "hal-rp2350/generated/structs/ppb.h"
#include "hal-rp2350/generated/structs/psm.h"
#include "hal-rp2350/generated/structs/sio.h"

namespace RP2350
{

static inline void multicore_fifo_push_blocking(uint32_t data)
{
    while (!SIO->get_FIFO_ST_RDY())
    {
        ;
    }
    SIO->FIFO_WR = data;
    __asm volatile("sev");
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
        __asm volatile("wfe");
    }

    return SIO->FIFO_RD;
}

static inline void multicore_launch_core1_raw(void (*entry)(void), void *sp,
                                              uint32_t vector_table)
{
    // Values to be sent in order over the FIFO from core 0 to core 1
    //
    // vector_table is value for VTOR register
    // sp is initial stack pointer (SP)
    // entry is the initial program counter (PC)
    const uint32_t cmd_sequence[] = {0,
                                     0,
                                     1,
                                     (uintptr_t)vector_table,
                                     (uintptr_t)sp,
                                     (uintptr_t)entry | 0x1};

    uint32_t seq = 0;
    do
    {
        uint32_t cmd = cmd_sequence[seq];
        // Always drain the READ FIFO (from core 1) before sending a 0
        if (!cmd)
        {
            multicore_fifo_drain();
            // Execute a SEV as core 1 may be waiting for FIFO space via WFE
            __asm volatile("sev");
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
    PSM->set_FRCE_OFF_proc1();
    while (!PSM->get_FRCE_OFF_proc1())
    {
        ;
    }
    PSM->clear_FRCE_OFF_proc1();
    while (!PSM->get_DONE_proc1())
    {
        ;
    }

    /* should be 0 */
    uint32_t value = multicore_fifo_pop_blocking();
    (void)value;
}

static Core1Main core1_trampoline;

void core1_main(void)
{
    core1_trampoline();
}

static byte_array<8192> core1_stack;

void launch_core1(Core1Main main)
{
    core1_trampoline = main;

    /* Full descending stack. */
    multicore_launch_core1_raw(
        core1_main, core1_stack.data() + core1_stack.size(), PPB->VTOR);
}

} // namespace RP2350
