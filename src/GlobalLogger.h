#pragma once

#include "coral/logging/LogInterface.h"

namespace RP2350
{

class GlobalLogger : public Coral::LogInterface<GlobalLogger>
{
  public:
    void vlog_impl(const char *fmt, va_list args);
};

GlobalLogger &global_logger();

} // namespace RP2350

#ifndef CORAL_LOGGER
#define CORAL_LOGGER ::RP2350::global_logger()
#endif

#include "coral/logging/macros.h"
