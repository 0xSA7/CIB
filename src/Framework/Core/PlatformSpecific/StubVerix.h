#ifndef STUBVERIX_H_
#define STUBVERIX_H_

#include "Stub.h"

namespace platform
{

class StubVerix: public Stub
{
public:

    StubVerix();

    std::string getPathToPersistentData() const;

    virtual void sleep(int time) const;

    /**
     * @brief Open magnetic stripe reader.
     * @return 0 on success, -1 on failure.
     * @note this function opens MSR device with flags @c O_RDONLY|O_NONBLOCK or similar.
     */
    virtual int openMsr() const;

    /**
     * @brief Close magnetic stripe reader.
     * @return 0 on success, -1 on failure.
     */
    virtual int closeMsr() const;

    /**
     * @brief Read data from magnetic stripe reader.
     * @param[in,out] data structure to read into
     *
     * @return 0 if read successful, -1 if no data
     */
    virtual int readMsr(MSRData& data) const;

    /**
     * @brief Check whether the named file exists
     * @param[in] fname name of the file, full or relative
     * @return whether the file exists
     */
    virtual bool fileExists(const char* fname) const;

private:
    /** Handle used to operate with magnetic stripe reader. */
    mutable int m_msrHandle;
};

} /* namespace platform */
#endif /* STUBVERIX_H_ */
