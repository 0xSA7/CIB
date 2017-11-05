#ifndef CAPABILITYCHECKER_H_
#define CAPABILITYCHECKER_H_

#include "PlatformCommon.h"

#include <string>

namespace platform
{

extern const char* VX520Model; ///< common name of VX520 device

extern const char* VX820Model; ///< common name of VX820 device

extern const char* MX9Model;  ///< common name of Mx9 devices

extern const char* VX675Model; ///< common name of VX675 device

/**
 * @brief This class abstracts out
 * getting info on device capabilities.
 */
class CapabilityChecker
{
public:
    /**
     * @brief Returns device name (e.g. VX820)
     */
    virtual std::string getDeviceName() const = 0;

    /**
     * @brief Returns boolean value indicating
     * whether a device has an internal printer
     */
    virtual bool hasInternalPrinter() const = 0;

    /**
     * @brief Returns boolean value indicating
     * whether a device has a color screen
     */
    virtual bool hasColorScreen() const = 0;

    /**
     * @brief Returns boolean value indicating
     * whether a device has a magstripe reader
     */
    virtual bool hasMagstripeReader() const = 0;

    /**
     * @brief Returns boolean value indicating
     * whether a device has a touch screen
     */
    virtual bool hasTouchScreen() const = 0;

    /**
     * @brief Returns boolean value indicating
     * whether a device has physical LEDs
     */
    virtual bool hasPhysicalLEDs() const = 0;

    /**
     * @brief Returns boolean value indicating
     * whether a ethernet interface is running
     */
    virtual bool isEthernetUp() const = 0;

protected:
    /**
     * @brief Gets device capabilities.
     *
	 * @return set of flags (see platform::common::Capabilities)
     */
    virtual unsigned int getCapabilities() const = 0;
};

} /* namespace platform */
#endif /* CAPABILITYCHECKER_H_ */
