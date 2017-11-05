#ifndef SYSTEM_H_
#define SYSTEM_H_

//#include "Config/ConfigData.h"

namespace platform
{

/**
 *
 * @brief Class System is designed in order to abstract out initialization
 * of a system at startup.
 */
class System
{

public:
    /**
     * @brief Sets logging level.
     *
     * @param[in] level integer number representing desired logging level
     *
     * @warning This functions makes checks using hardcoded values.
     */
    virtual void setLogLevel(unsigned int level) const = 0;

    /**
     * @brief Initializes logging and VATS (if configured accordingly) at startup.
     * It is better to call init() at the application startup (in #uiMain()).
     */
    virtual void init() const = 0;


protected:
    /**
     * @brief Deinitializes devices in the end.
     */
    virtual void deinit() const = 0;

};

} /* namespace platform */
#endif /* SYSTEM_H_ */
