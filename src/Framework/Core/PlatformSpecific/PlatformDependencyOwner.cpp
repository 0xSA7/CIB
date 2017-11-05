#include "PlatformDependencyOwner.h"

#ifdef _VRXEVO
#include "CapabilityCheckerVerix.h"
#include "StubVerix.h"
#include "SystemVerix.h"
#else
#include "CapabilityCheckerVOS.h"
#include "StubVOS.h"
#include "SystemVOS.h"
#endif

namespace platform
{

#ifdef _VRXEVO
static const Platform m_platform = VERIX;
#else
#include <locale.h>
static const Platform m_platform = VOS;
#endif

Platform PlatformDependencyOwner::getPlatform()
{
    return m_platform;
}

#ifdef _VRXEVO
const Stub& PlatformDependencyOwner::getStub()
{
    static const StubVerix m_stub;
    return m_stub;
}
#else
const Stub& PlatformDependencyOwner::getStub()
{
    static const StubVOS m_stub;
    return m_stub;
}
#endif

#ifdef _VRXEVO
const System& PlatformDependencyOwner::getSystem()
{
    static const SystemVerix m_system;
    return m_system;
}
#else
const System& PlatformDependencyOwner::getSystem()
{
    static const SystemVOS m_system;
    return m_system;
}
#endif

#ifdef _VRXEVO
const CapabilityChecker& PlatformDependencyOwner::getCapChecker()
{
    static const CapabilityCheckerVerix m_capabilityChecker;
    return m_capabilityChecker;
}
#else
const CapabilityChecker& PlatformDependencyOwner::getCapChecker()
{
    static const CapabilityCheckerVOS m_capabilityChecker;
    return m_capabilityChecker;
}
#endif

} /* namespace platform */
