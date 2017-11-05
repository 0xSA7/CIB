#ifndef HWDEPENDENCYOWNER_H_
#define HWDEPENDENCYOWNER_H_

#include "CapabilityChecker.h"
#include "Stub.h"
#include "System.h"

/**
 * @namespace platform contains platform specific code
 */
namespace platform
{

/**
 * @enum    Platform
 *
 * @brief   Values represent supported platforms.
 **/
enum Platform
{
    VOS, VERIX
};

/**
 *
 * @brief Class PlatformDependencyOwner is designed in order
 * to abstract out platform dependent code for different platforms
 * (Verix and VOS).
 *
 *
 */
class PlatformDependencyOwner
{
public:
    static Platform getPlatform();

    /**
     * @return constant reference to Stub class
     */
    static const Stub& getStub();

    /**
     * @return constant reference to System class
     */
    static const System& getSystem();

    /**
     * @return constant reference to CapabilityChecker class
     */
    static const CapabilityChecker& getCapChecker();
};

} /* namespace platform */
#endif /* HWDEPENDENCYOWNER_H_ */
