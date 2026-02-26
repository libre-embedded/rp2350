#include "hal-rp2350/generated/structs/io_bank0.h"
#include "hal-rp2350/generated/structs/pads_bank0.h"
#include "hal-rp2350/generated/structs/resets.h"
#include "hal-rp2350/generated/structs/sio.h"
#include "hal-rp2xxx/binary_info.h"

bi_decl(bi_program_name("test_file"));
bi_decl(bi_program_description("Bring-up testing."));

int main(void)
{
    using namespace RP2350;

    float a = 0.0f;
    for (int i = 0; i < 1000; i++)
    {
        a *= 2.0f;
        a /= 2.0f;
    }

    PADS_BANK0->clear_GPIO25_ISO();

    IO_BANK0->set_GPIO25_CTRL_FUNCSEL(
        IO_BANK0_GPIO25_CTRL_FUNCSEL::siob_proc_25);
    SIO->GPIO_OE_SET = 1u << 25u;

    while (1)
    {
        SIO->GPIO_OUT_XOR = 1u << 25u;

        for (int i = 0; i < 50000; i++)
        {
            a *= 2.0f;
            a /= 2.0f;
        }
    }

    return 0;
}
