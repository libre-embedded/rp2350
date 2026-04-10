// clang-format off

.section .data

.p2align 6
.global __vectors, __VECTOR_TABLE
__VECTOR_TABLE:
__vectors:

// Hardware vector table for standard RISC-V interrupts, indicated by `mtvec`.

.option push
.option norvc
.option norelax
j isr_riscv_machine_exception
.word 0
.word 0
j isr_riscv_machine_soft_irq
.word 0
.word 0
.word 0
j isr_riscv_machine_timer
.word 0
.word 0
.word 0
// j isr_riscv_machine_external_irq -> inlined below
.option pop

#if defined(__riscv_c) || defined(__riscv_zca)
// RISC-V with compressed instructions: NOTE that this is dependent on the size of the code
#define VTABLE_FIRST_IRQ 0x34
#else
// RISC-V without compressed instructions:
#define VTABLE_FIRST_IRQ 0x48
#endif

#include "rvcsr.h"

// External IRQ dispatch, inlined into the last vector table slot. Note if
// this code is modified, the VTABLE_FIRST_IRQ define in platform_defs.h also
// needs to be modified (it identifies the beginning of the soft vector table)
.global isr_riscv_machine_external_irq
.weak isr_riscv_machine_external_irq
isr_riscv_machine_external_irq:
    // Save caller saves and exception return state whilst IRQs are disabled.
    // We can't be preempted during this time, but if a higher-priority IRQ
    // arrives before we read meinext, that will be the one we enter.
    addi sp, sp, -80
    sw ra,  0(sp)
    sw t0,  4(sp)
    sw t1,  8(sp)
    sw t2, 12(sp)
    sw a0, 16(sp)
    sw a1, 20(sp)
    sw a2, 24(sp)
    sw a3, 28(sp)
    sw a4, 32(sp)
    sw a5, 36(sp)
    sw a6, 40(sp)
    sw a7, 44(sp)
    sw t3, 48(sp)
    sw t4, 52(sp)
    sw t5, 56(sp)
    sw t6, 60(sp)
    csrr a0, mepc
    csrr a1, mstatus
    sw a0, 64(sp)
    sw a1, 68(sp)
save_meicontext:
    // Make sure to set meicontext.clearts to clear+save mie.msie/mtie along
    // with ext IRQ context. We don't let these preempt ext IRQs because they
    // clear meicontext.mreteirq, which breaks __get_current_exception().
    csrrsi a2, RVCSR_MEICONTEXT_OFFSET, RVCSR_MEICONTEXT_CLEARTS_BITS
    sw a2, 72(sp)

get_first_irq:
    // Sample the current highest-priority active IRQ (left-shifted by 2) from
    // meinext, and write 1 to meinext.update to update meicontext with the
    // preemption priority and IRQ number of this IRQ
    csrrsi a0, RVCSR_MEINEXT_OFFSET, RVCSR_MEINEXT_UPDATE_BITS
    // MSB will be set if there is no active IRQ at the current priority level
    bltz a0, no_more_irqs
dispatch_irq:
    // Preemption priority was configured by meinext update, so enable preemption:
    csrsi mstatus, 0x8
    // <- from this point we can be preempted by a higher-priority interrupt.
    // meinext is pre-shifted by 2, so only an add is required to index table
    lui a1, %hi(__soft_vector_table)
    add a1, a1, a0
    lw a1, %lo(__soft_vector_table)(a1)
    jalr ra, a1
    // Disable IRQs on returning so we can sample the next IRQ
    csrci mstatus, 0x8
get_next_irq:
    // Get the next-highest-priority IRQ that is active at this level. If
    // there is such an IRQ, update meicontext with new preemption priority.
    csrrsi a0, RVCSR_MEINEXT_OFFSET, RVCSR_MEINEXT_UPDATE_BITS
    // MSB will be set if there is no active IRQ at the current priority level
    bgez a0, dispatch_irq

no_more_irqs:
    // Restore saved context and return from IRQ
    lw a0, 64(sp)
    lw a1, 68(sp)
    lw a2, 72(sp)
    csrw mepc, a0
    csrw mstatus, a1
    csrw RVCSR_MEICONTEXT_OFFSET, a2
    lw ra,  0(sp)
    lw t0,  4(sp)
    lw t1,  8(sp)
    lw t2, 12(sp)
    // skip a0 for now
    lw a1, 20(sp)
    lw a2, 24(sp)
    lw a3, 28(sp)
    lw a4, 32(sp)
    lw a5, 36(sp)
    lw a6, 40(sp)
    lw a7, 44(sp)
    lw t3, 48(sp)
    lw t4, 52(sp)
    lw t5, 56(sp)
    lw t6, 60(sp)
    // Before popping the stack frame, check if there is a new IRQ, and if so,
    // abandon the mret and take the IRQ. This avoids a worst-case (restore ->
    // mret -> enter -> save) latency. Note since we have already restored
    // meicontext, we will have to re-save it, to re-clear mtie/msie.
check_irq_before_exit:
    csrr a0, RVCSR_MEINEXT_OFFSET
    bgez a0, save_meicontext
    lw a0, 16(sp)
    addi sp, sp, 80
    mret


// Default software vector table for system interrupts, routed through
// mip.meip. Note this is assumed in e.g. hardware_irq to begin exactly 0x34
// words after the hardware vector table indicated by mtvec (defined above).
.p2align 4
.global __soft_vector_table
__soft_vector_table:
.macro vtable_irq_n n
.word isr_irq\n
.endm

#ifndef NUM_IRQS
#define NUM_IRQS _u(52)
#endif

#ifndef PICO_NUM_VTABLE_IRQS
#define PICO_NUM_VTABLE_IRQS NUM_IRQS
#endif

.set IRQN, 0
.rept PICO_NUM_VTABLE_IRQS
vtable_irq_n IRQN
.set IRQN, IRQN + 1
.endr

// all default trap handlers do nothing, and we can check for them being set to our
// default values by seeing if they point to somewhere between __defaults_isrs_start and __default_isrs_end
.global __default_isrs_start
__default_isrs_start:

// Declare a weak symbol for each ISR.
// By default, they will fall through to the undefined IRQ handler below (breakpoint),
// but can be overridden by C functions with correct name.

.macro decl_isr name
.weak \name
\name:
.endm

.macro decl_isr_bkpt name
.weak \name
\name:
    ebreak
.endm

isr_riscv_machine_exception:
    // mscratch = 0 outside of exception handler. mscratch = user ra during
    // exception handler. Assume 0 is not a valid ra.
    csrrw ra, mscratch, ra
    bnez ra, __nested_exception
    // Exception handler runs on foreground stack: this may fault, but we will
    // catch the fault and go to __nested_exception.
    addi sp, sp, -64
    // Work downward, to ensure that after tripping a stack guard PMP region
    // we re-trip it before trashing memory below the guard.
    sw t6, 60(sp)
    sw t5, 56(sp)
    sw t4, 52(sp)
    sw t3, 48(sp)
    sw a7, 44(sp)
    sw a6, 40(sp)
    sw a5, 36(sp)
    sw a4, 32(sp)
    sw a3, 28(sp)
    sw a2, 24(sp)
    sw a1, 20(sp)
    sw a0, 16(sp)
    sw t2, 12(sp)
    sw t1,  8(sp)
    sw t0,  4(sp)
    // ra already saved

    // Using unsigned comparison for double-ended bounds check
    csrr ra, mcause
    li t6, 11 // XCAUSE_ECALL_M
    bltu t6, ra, __unhandled_exception

    // Enter exception through table
    la t6, __riscv_exception_table
    sh2add ra, ra, t6
    lw ra, (ra)
    jalr ra, ra

    // Restore saved registers
    lw t6, 60(sp)
    lw t5, 56(sp)
    lw t4, 52(sp)
    lw t3, 48(sp)
    lw a7, 44(sp)
    lw a6, 40(sp)
    lw a5, 36(sp)
    lw a4, 32(sp)
    lw a3, 28(sp)
    lw a2, 24(sp)
    lw a1, 20(sp)
    lw a0, 16(sp)
    lw t2, 12(sp)
    lw t1,  8(sp)
    lw t0,  4(sp)
    // ra restored from mscratch
    addi sp, sp, 64

    // Restore mscratch to 0 to avoid tripping next exception
    csrrw ra, mscratch, zero
    mret

// Note the mip.mtip is also available as SIO_IRQ_MTIMECMP, and this may be a
// better option, because it plays nicely with interrupt preemption.
decl_isr_bkpt isr_riscv_machine_timer
decl_isr_bkpt isr_riscv_machine_soft_irq

// Declare all the ISR labels
.macro decl_isr_n n
.if \n < PICO_NUM_VTABLE_IRQS
    decl_isr isr_irq\n
.elseif \n < NUM_IRQS
    // We declare a strong label, so user can't override, since there is no vtable entry
    .type isr_irq\n,%function
    .thumb_func
    isr_irq\n:
.endif
.endm

.set IRQN, 0
.rept PICO_NUM_VTABLE_IRQS
decl_isr_n IRQN
.set IRQN, IRQN + 1
.endr
    // fall through

// All unhandled USER IRQs fall through to here. Note there is no way to get
// the "current exception" on RISC-V (as there is no such thing -- the
// hardware does not model the exception lifecycle like on Arm) so instead we
// just pass the IRQ number into the IRQ handler in a0.
.global __unhandled_user_irq
__unhandled_user_irq:
.global unhandled_user_irq_num_in_a0
unhandled_user_irq_num_in_a0:
    // The dispatch code will have left IRQ << 2 in a0 from its meinext read,
    // so just need to shift it back down
    srli a0, a0, 2
    ebreak

.global __default_isrs_end
__default_isrs_end:

.p2align 2
.global __riscv_exception_table
__riscv_exception_table:
.word isr_riscv_machine_instr_align_exception
.word isr_riscv_machine_instr_fault_exception
.word isr_riscv_machine_instr_illegal_exception
.word isr_riscv_machine_ebreak_exception
.word isr_riscv_machine_load_align_exception
.word isr_riscv_machine_load_fault_exception
.word isr_riscv_machine_store_align_exception
.word isr_riscv_machine_store_fault_exception
.word isr_riscv_machine_ecall_umode_exception
.word isr_riscv_machine_ecall_smode_exception
.word __unhandled_exception // reserved
.word isr_riscv_machine_ecall_mmode_exception

decl_isr isr_riscv_machine_instr_align_exception
decl_isr_bkpt isr_riscv_machine_instr_fault_exception
decl_isr_bkpt isr_riscv_machine_instr_illegal_exception
decl_isr isr_riscv_machine_ebreak_exception
decl_isr isr_riscv_machine_load_align_exception
decl_isr isr_riscv_machine_load_fault_exception
decl_isr isr_riscv_machine_store_align_exception
decl_isr isr_riscv_machine_store_fault_exception
decl_isr isr_riscv_machine_ecall_umode_exception
decl_isr isr_riscv_machine_ecall_smode_exception
decl_isr isr_riscv_machine_ecall_mmode_exception
    // fall through

// Reach here when executing an exception that did not have a non-default
// handler assigned. Since a breakpoint will cause another exception if the
// debugger is not connected, we can't have an ebreak here. Just spin the
// core forever. You can check `mcause` and `mepc` to see what happened and
// where.
.global __unhandled_exception
__unhandled_exception:
    // Restore original registers and stack pointer so debugger can backtrace
    csrr ra, mscratch
    lw t6, 60(sp)
    addi sp, sp, -64
    // Second symbol here just to make it clearer in the debugger why you got
    // here; the entry point can appear labelled with the name of any one of the
    // unhandled exceptions, which is less clear.
.global __halt_on_unhandled_exception
__halt_on_unhandled_exception:
1:
    j 1b

// Detected an exception occurring whilst running an exception handler. State
// of original exception was trashed by new exception, so this is not
// recoverable. Best we can do is to halt now to avoid further trashing.
__nested_exception:
1:
    j 1b
