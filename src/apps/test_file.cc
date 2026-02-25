#include "hal-rp2xxx/binary_info.h"

bi_decl(bi_program_name("test_file"));
bi_decl(bi_program_description("Bring-up testing."));

int main(void)
{
    float a = 0.0f;
    for (int i = 0; i < 1000; i++)
    {
        a *= 2.0f;
        a /= 2.0f;
    }

    while (1)
    {
        ;
    }

    return 0;
}
