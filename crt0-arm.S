// clang-format off

.syntax unified
.cpu cortex-m33
.thumb

.section .binary_info_header, "a"

#define BINARY_INFO_MARKER_START 0x7188ebf2
#define BINARY_INFO_MARKER_END 0xe71aa390

binary_info_header:
.word BINARY_INFO_MARKER_START
.word __binary_info_start
.word __binary_info_end
.word data_cpy_table
.word BINARY_INFO_MARKER_END

.p2align 2
data_cpy_table:
.word __etext
.word __data_start
.word __data_end
.word 0

#define PICOBIN_BLOCK_MARKER_START 0xffffded3
#define PICOBIN_BLOCK_MARKER_END 0xab123579
#define PICOBIN_BLOCK_ITEM_1BS_IMAGE_TYPE               _u(0x42)
#define PICOBIN_BLOCK_ITEM_2BS_IGNORED          (_u(0x80) | _u(0x7e))
#define PICOBIN_BLOCK_ITEM_2BS_LAST             (_u(0x80) | _u(0x7f))

#define _u(x) x ## u

#define _PICOBIN_INDEX_TO_BITS(y, x) (y ## x << y ## _LSB)
#define PICOBIN_INDEX_TO_BITS(y, x) (y ## _ ## x << y ## _LSB)

#define PICOBIN_IMAGE_TYPE_IMAGE_TYPE_LSB            _u(0)
#define PICOBIN_IMAGE_TYPE_IMAGE_TYPE_BITS           _u(0x000f)
#define PICOBIN_IMAGE_TYPE_IMAGE_TYPE_INVALID        _u(0x0)
#define PICOBIN_IMAGE_TYPE_IMAGE_TYPE_EXE            _u(0x1)
#define PICOBIN_IMAGE_TYPE_IMAGE_TYPE_DATA           _u(0x2)
#define PICOBIN_IMAGE_TYPE_IMAGE_TYPE_AS_BITS(x) _PICOBIN_INDEX_TO_BITS(PICOBIN_IMAGE_TYPE_IMAGE_TYPE, _ ## x)

#define PICOBIN_IMAGE_TYPE_EXE_SECURITY_LSB          _u(4)
#define PICOBIN_IMAGE_TYPE_EXE_SECURITY_BITS         _u(0x0030)
#define PICOBIN_IMAGE_TYPE_EXE_SECURITY_UNSPECIFIED  _u(0x0)
#define PICOBIN_IMAGE_TYPE_EXE_SECURITY_NS           _u(0x1)
#define PICOBIN_IMAGE_TYPE_EXE_SECURITY_S            _u(0x2)
#define PICOBIN_IMAGE_TYPE_EXE_SECURITY_AS_BITS(x) _PICOBIN_INDEX_TO_BITS(PICOBIN_IMAGE_TYPE_EXE_SECURITY, _ ## x)

#define PICOBIN_IMAGE_TYPE_EXE_CPU_LSB               _u(8)
#define PICOBIN_IMAGE_TYPE_EXE_CPU_BITS              _u(0x0700)
#define PICOBIN_IMAGE_TYPE_EXE_CPU_ARM               _u(0)
#define PICOBIN_IMAGE_TYPE_EXE_CPU_RISCV             _u(1)
#define PICOBIN_IMAGE_TYPE_EXE_CPU_VARMULET          _u(2)
#define PICOBIN_IMAGE_TYPE_EXE_CPU_AS_BITS(x) _PICOBIN_INDEX_TO_BITS(PICOBIN_IMAGE_TYPE_EXE_CPU, _ ## x)

#define PICOBIN_IMAGE_TYPE_EXE_EXTRA_SECURITY_LSB    _u(11)
#define PICOBIN_IMAGE_TYPE_EXE_EXTRA_SECURITY_BITS   _u(0x0800)

#define PICOBIN_IMAGE_TYPE_EXE_CHIP_LSB              _u(12)
#define PICOBIN_IMAGE_TYPE_EXE_CHIP_BITS             _u(0x7000)
#define PICOBIN_IMAGE_TYPE_EXE_CHIP_RP2040           _u(0)
#define PICOBIN_IMAGE_TYPE_EXE_CHIP_RP2350           _u(1)
#define PICOBIN_IMAGE_TYPE_EXE_CHIP_AS_BITS(x) _PICOBIN_INDEX_TO_BITS(PICOBIN_IMAGE_TYPE_EXE_CHIP, _ ## x)

#define PICOBIN_IMAGE_TYPE_EXE_TBYB_BITS             _u(0x8000)

.section .embedded_block, "a"
.p2align 2
embedded_block:
.word PICOBIN_BLOCK_MARKER_START
.byte PICOBIN_BLOCK_ITEM_1BS_IMAGE_TYPE
.byte 0x1
.hword PICOBIN_IMAGE_TYPE_IMAGE_TYPE_AS_BITS(EXE) | \
	PICOBIN_IMAGE_TYPE_EXE_SECURITY_AS_BITS(UNSPECIFIED) | \
	PICOBIN_IMAGE_TYPE_EXE_CPU_AS_BITS(RISCV) | \
	PICOBIN_IMAGE_TYPE_EXE_CHIP_AS_BITS(RP2350)

.byte PICOBIN_BLOCK_ITEM_2BS_LAST
.hword (embedded_block_end - embedded_block - 16 ) / 4
.byte 0
.word embedded_end_block - embedded_block
.word PICOBIN_BLOCK_MARKER_END
embedded_block_end:

.section .embedded_end_block, "a"
.p2align 2
embedded_end_block:
.word PICOBIN_BLOCK_MARKER_START
.byte PICOBIN_BLOCK_ITEM_2BS_IGNORED
.byte 0x1
.hword 0
.byte PICOBIN_BLOCK_ITEM_2BS_LAST
.hword (embedded_end_block_end - embedded_end_block - 16 ) / 4
.byte 0
// offset from this block to first block
.word embedded_block - embedded_end_block
.word PICOBIN_BLOCK_MARKER_END
embedded_end_block_end:

.section .reset, "ax"

#define PPB_BASE _u(0xe0000000)
#define ARM_CPU_PREFIXED(x) M33_ ## x
#define M33_VTOR_OFFSET _u(0x0ed08)

.type _entry_point,%function
.thumb_func
.global _entry_point
_entry_point:
    // ldr r0, = PPB_BASE + M33_CPACR_OFFSET
    // movs r1, #ARM_CPU_PREFIXED(CPACR_CP7_BITS)
    // str r1, [r0]
    // only initialize canary seeds if they haven't been (as to do so twice is a fault)
    // mrc p7, #1, apsr_nzcv, c0, c0, #0
    // bmi 1f
    // i dont think it much matters what we initialized to, as to have gotten here we must have not
    // gone thru the bootrom (which a secure boot would have)
    // mcrr p7, #8, r0, r0, c0
    // mcrr p7, #8, r0, r0, c1
    // sev
1:
    movs r0, #0
    msr msplim, r0

    ldr r0, =__weak_interrupt_vector

_enter_vtable_in_r0:
    ldr r1, =(PPB_BASE + M33_VTOR_OFFSET)
    str r0, [r1]
    ldmia r0!, {r1, r2}
    msr msp, r1
    bx r2
