#include "hal-rp2xxx/binary_info.h"

namespace RP2350
{

extern "C"
{
    extern char __flash_binary_end;
}
bi_decl(bi_binary_end((intptr_t)&__flash_binary_end));
bi_decl(bi_program_build_date_string(__DATE__));
bi_decl(bi_program_url("https://libre-embedded.com"));

} // namespace RP2350
