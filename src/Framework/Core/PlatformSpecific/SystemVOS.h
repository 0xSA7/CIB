#ifndef SYSTEMVOS_H_
#define SYSTEMVOS_H_

#include "System.h"

namespace platform
{

class SystemVOS: public System
{
public:

    virtual void setLogLevel(unsigned int level) const;

    /**
     * @brief Initializes devices at startup.
     */
    virtual void init() const;

    /**
     * @brief Deinitializes devices in the end.
     */
    virtual void deinit() const;

};

} /* namespace platform */
#endif /* SYSTEMVOS_H_ */
