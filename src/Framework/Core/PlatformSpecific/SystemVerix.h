#ifndef SYSTEMVERIX_H_
#define SYSTEMVERIX_H_

#include "System.h"

namespace platform
{

class SystemVerix: public System
{
public:

    SystemVerix();
    ~SystemVerix();

    void setLogLevel(unsigned int level) const;

    /**
     * @brief Initializes devices at startup.
     */
    virtual void init() const;

protected:
    /**
     * @brief Deinitializes devices in the end.
     */
    virtual void deinit() const;


};

} /* namespace platform */
#endif /* SYSTEMVERIX_H_ */
