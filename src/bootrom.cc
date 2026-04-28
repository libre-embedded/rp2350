#include "bootrom.h"
#include <cstdint>

namespace RP2350
{

typedef void *(*rom_table_lookup_fn)(uint32_t code, uint32_t mask);

#define BOOTROM_ENTRY_OFFSET 0x7dfc
#define BOOTROM_WELL_KNOWN_PTR_SIZE 2
#define BOOTROM_TABLE_LOOKUP_ENTRY_OFFSET                                     \
    (BOOTROM_ENTRY_OFFSET - BOOTROM_WELL_KNOWN_PTR_SIZE)
#define RT_FLAG_FUNC_RISCV 0x0001

static inline __attribute__((__always_inline__)) void *rom_func_lookup_inline(
    uint32_t code)
{
    rom_table_lookup_fn rom_table_lookup = (rom_table_lookup_fn)(uintptr_t)*(
        uint16_t *)(BOOTROM_TABLE_LOOKUP_ENTRY_OFFSET);
    return rom_table_lookup(code, RT_FLAG_FUNC_RISCV);
}

static inline uint32_t rom_table_code(char c1, char c2)
{
    return (c2 << 8) | c1;
}

/* 5.4.8.24 */
typedef int (*reboot_fn)(uint32_t flags, uint32_t delay_ms, uint32_t p0,
                         uint32_t p1);

void reset(bool bootloader)
{
    reboot_fn reboot =
        (reboot_fn)rom_func_lookup_inline(rom_table_code('R', 'B'));

    uint32_t flags = 0;
    uint32_t p0 = 0;
    uint32_t p1 = 0;
    if (bootloader)
    {
        flags |= 0x02;
        /* Assumes Pico 2 (board LED). */
        p0 |= 0x20;
        p1 = 25;
    }
    reboot(flags, 100, p0, p1);
}

} // namespace RP2350
