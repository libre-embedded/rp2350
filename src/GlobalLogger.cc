#include "GlobalLogger.h"
#include "Core.h"
#include "hazard3.h"

namespace RP2350
{

void GlobalLogger::vlog_impl(const char *fmt, va_list args)
{
    if (riscv_read_csr(mhartid))
    {
        get_core<1>().vlog_impl(fmt, args);
    }
    else
    {
        get_core<0>().vlog_impl(fmt, args);
    }
}

static auto _global_logger = GlobalLogger();

GlobalLogger &global_logger()
{
    return _global_logger;
}

} // namespace RP2350
