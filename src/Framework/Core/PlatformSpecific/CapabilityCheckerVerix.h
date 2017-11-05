#ifndef CAPABILITYCHECKERVERIX_H_
#define CAPABILITYCHECKERVERIX_H_

#include "CapabilityChecker.h"

namespace platform
{

/**
 * @brief This class abstracts out
 * getting info on device capabilities.
 */
class CapabilityCheckerVerix: public CapabilityChecker
{
public:

    CapabilityCheckerVerix()
    {
    }

    virtual std::string getDeviceName() const;

    virtual bool hasInternalPrinter() const;

    virtual bool hasColorScreen() const;

    virtual bool hasMagstripeReader() const;

    virtual bool hasTouchScreen() const;

    virtual bool hasPhysicalLEDs() const;

    virtual bool isEthernetUp() const;

protected:
    virtual unsigned int getCapabilities() const;
};

} /* namespace platform */
#endif /* CAPABILITYCHECKERVERIX_H_ */
