#ifndef STUB_H_
#define STUB_H_

#include <stdint.h>
#include <string>
// include time.h. For VRX its time2.h for VOS its time.h (std from linux)
#ifdef _VRXEVO
#include <time2.h>
#endif

#ifdef _VOS
#include <time.h>
#endif

#include "vrx_compat.h"

namespace platform {

/**
 *
 *  @brief Contains member functions which route
 *  calls to corresponding functions from libraries.
 *  @warning Eventually this class will disappear (when missing libraries
 *  are available for Verix platform).
 */
class Stub {
public:

    virtual ~Stub() {
    }

    /**
     * @brief returns path to persistent data
     */
    virtual std::string getPathToPersistentData() const = 0;

    virtual void sleep(int time) const = 0;

    /**
     * @brief MSR track status codes
     */
    enum MSRTrackStatus {
        tsNoData, ///< No data on this track
        tsOk, ///< data has been read and decoded
        tsError
    ///< Error occurred (like data format, etc.)
    };

    static const uint8_t MSR_TRACK_BUF_SIZE = 128;

    /**
     * @brief Structure for reading MSR track
     */
    struct MSRTrackData {
        MSRTrackStatus status; ///< Status of track reading & decoding
        uint8_t length; ///< Length of decoded track data in bytes
        char data[MSR_TRACK_BUF_SIZE]; ///< Buffer that holds zero-terminated track data
    };

    /**
     * @brief Structure for reading magnetic card
     */
    struct MSRData {
        MSRTrackData track1; ///< data from track 1
        MSRTrackData track2; ///< data from track 2
        MSRTrackData track3; ///< data from track 3
    };

    /**
     * @brief Open magnetic stripe reader.
     * @return 0 on success, -1 on failure.
     * @note this function opens MSR device with flags @c O_RDONLY|O_NONBLOCK or similar.
     */
    virtual int openMsr() const = 0;

    /**
     * @brief Close magnetic stripe reader.
     * @return 0 on success, -1 on failure.
     */
    virtual int closeMsr() const = 0;

    /**
     * @brief Read data from magnetic stripe reader.
     * @param[in,out] data structure to read into
     * @return 0 if read successful, -1 if no data
     * @note this function makes sure the raw data read for each track is zero terminated
     */
    virtual int readMsr(MSRData& data) const = 0;

    /**
     * @brief Check whether the named file exists
     * @param[in] fname name of the file, full or relative
     * @return whether the file exists
     */
    virtual bool fileExists(const char* fname) const = 0;

protected:
    std::string m_localeName;

};

} /* namespace platform */
#endif /* STUB_H_ */
