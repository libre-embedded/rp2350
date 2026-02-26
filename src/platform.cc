#include <cstdint>
namespace RP2350
{
__attribute__((
    section(".init.after"))) static const uint32_t boilerplate[5] = {
    0xffffded3, 0x11010142, 0x000001ff, 0x00000000, 0xab123579};
} // namespace RP2350
