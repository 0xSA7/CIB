#ifndef STUBVOS_H_
#define STUBVOS_H_

#include "Stub.h"

namespace platform
{

class StubVOS: public Stub
{
public:

    StubVOS();

    std::string getPathToPersistentData() const;

    virtual void sleep(int time) const;


    /**
     * @brief Open magnetic stripe reader.
     * @return error code
     * @note this function opens MSR device with flags @c O_RDONLY|O_NONBLOCK or similar.
     */
    virtual int openMsr() const;

    /**
     * @brief Close magnetic stripe reader.
     *
     * @return error code
     */
    virtual int closeMsr() const;

    /**
     * @brief Read data from magnetic stripe reader.
     * @param[in,out] data structure to read into
     * @return 0 if read successful, -1 if no data
     * @note this function makes sure the raw data read for each track is zero terminated
     */
    virtual int readMsr(MSRData& data) const;

    /**
     * @brief Check whether the named file exists
     * @param[in] fname name of the file, full or relative
     * @return whether the file exists
     */
    virtual bool fileExists(const char* fname) const;
};

} /* namespace platform */
#endif /* STUBVOS_H_ */
