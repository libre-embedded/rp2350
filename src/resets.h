#pragma once

#include "hal-rp2350/generated/structs/resets.h"

#ifndef BOUNCE
#define BOUNCE(param)                                                         \
    RESETS->set_RESET_##param();                                              \
    RESETS->clear_RESET_##param();                                            \
    while (!RESETS->get_RESET_DONE_##param())                                 \
    {                                                                         \
        ;                                                                     \
    }
#endif
