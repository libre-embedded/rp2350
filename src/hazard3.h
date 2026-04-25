#pragma once

#include <cstdint>

#ifndef __hazard3_block
#define __hazard3_block() asm volatile("slt x0, x0, x0" : : : "memory")
#endif

#ifndef __hazard3_unblock
#define __hazard3_unblock() asm volatile("slt x0, x0, x1" : : : "memory")
#endif

#ifndef _riscv_read_csr
#define _riscv_read_csr(csrname)                                              \
    __extension__({                                                           \
        uint32_t __csr_tmp_u32;                                               \
        asm volatile("csrr %0, " #csrname : "=r"(__csr_tmp_u32));             \
        __csr_tmp_u32;                                                        \
    })
#endif

#ifndef riscv_read_csr
#define riscv_read_csr(csrname) _riscv_read_csr(csrname)
#endif

#ifndef _riscv_set_csr
#define _riscv_set_csr(csrname, data)                                         \
    __extension__({                                                           \
        if (__builtin_constant_p(data) && !((data) & -32u))                   \
        {                                                                     \
            asm volatile("csrsi " #csrname ", %0" : : "i"(data));             \
        }                                                                     \
        else                                                                  \
        {                                                                     \
            asm volatile("csrs " #csrname ", %0" : : "r"(data));              \
        }                                                                     \
    })
#endif

#ifndef riscv_set_csr
#define riscv_set_csr(csrname, data) _riscv_set_csr(csrname, data)
#endif

#ifndef _riscv_write_csr
#define _riscv_write_csr(csrname, data)                                       \
    __extension__({                                                           \
        if (__builtin_constant_p(data) && !((data) & -32u))                   \
        {                                                                     \
            asm volatile("csrwi " #csrname ", %0" : : "i"(data));             \
        }                                                                     \
        else                                                                  \
        {                                                                     \
            asm volatile("csrw " #csrname ", %0" : : "r"(data));              \
        }                                                                     \
    })
#endif

#ifndef riscv_write_csr
#define riscv_write_csr(csrname, data) _riscv_write_csr(csrname, data)
#endif

#ifndef _riscv_clear_csr
#define _riscv_clear_csr(csrname, data)                                       \
    __extension__({                                                           \
        if (__builtin_constant_p(data) && !((data) & -32u))                   \
        {                                                                     \
            asm volatile("csrci " #csrname ", %0" : : "i"(data));             \
        }                                                                     \
        else                                                                  \
        {                                                                     \
            asm volatile("csrc " #csrname ", %0" : : "r"(data));              \
        }                                                                     \
    })
#endif

#ifndef riscv_clear_csr
#define riscv_clear_csr(csrname, data) _riscv_clear_csr(csrname, data)
#endif
