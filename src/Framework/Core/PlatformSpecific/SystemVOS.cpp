#ifdef _VOS
#include "SystemVOS.h"

#include <string>
#include <log/liblog.h>

#ifdef _VATS
#include <vats/atslib.h>
#endif

//#include "Config/keys.h"

static const std::string CHANNEL_NAME = "RefApp";

namespace platform
{

void SystemVOS::setLogLevel(unsigned int level) const
{
    if (level <= (unsigned int) LOGAPI_TRACE)
        LogAPI_SetLevel((LogAPI_Levels) level);
}

void SystemVOS::init() const
{
    LogAPI_Levels level;
    LOGAPI_INIT(CHANNEL_NAME.c_str());
#ifdef _DEBUG
        level = LOGAPI_TRACE;
#else
        level = LOGAPI_INFO;
#endif
    LOGAPI_SETLEVEL(level);
#ifdef _VATS
    (void)AtsInitVOS("RefApp", (int)(ATSREG_GUI|ATSREG_PRINTER|ATSREG_KEYBOARD|ATSREG_KEYBOARD) );
#endif
}

void SystemVOS::deinit() const
{
}

} /* namespace platform */
#endif
