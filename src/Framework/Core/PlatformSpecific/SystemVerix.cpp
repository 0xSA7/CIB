#ifdef _VRXEVO
#include "SystemVerix.h"

#include <stdarg.h>
#include <eoslog.h>
#include <svc.h>

#ifdef _VATS
#include <vats/atslib.h>
#endif

namespace platform
{

SystemVerix::SystemVerix()
{
}

    SystemVerix::~SystemVerix()
    {
        deinit();
    }

    void SystemVerix::setLogLevel(unsigned int level) const
    {
        LOG_SET_FILTER(level);
    }

    void SystemVerix::init() const
    {
        EOSLOG_INIT("RefApp", LOGSYS_OS, 0xFFFFFFFF);
    }

    void SystemVerix::deinit() const
    {
    }

} /* namespace platform */
#endif
