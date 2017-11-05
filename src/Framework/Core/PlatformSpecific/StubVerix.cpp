#ifdef _VRXEVO
#include "StubVerix.h"

#include <string.h>
#include <svc.h>

#include <eoslog.h>

namespace platform
{

StubVerix::StubVerix() :
    m_msrHandle(-1)
{
}

std::string StubVerix::getPathToPersistentData() const
{
    return std::string("");
}

void StubVerix::sleep(int time) const
{
    SVC_WAIT(time);
}

int StubVerix::openMsr() const
{
    m_msrHandle = ::open(DEV_CARD, 0);
    //DBGF_TRACE("open() returned: %d", m_msrHandle);
    return (m_msrHandle < 0 ? -1 : 0);
}

int StubVerix::closeMsr() const
{
    return ::close(m_msrHandle);
}

static int copyTrack(char*& src, const char* const srcEnd, Stub::MSRTrackData& dst)
{
    if (src >= srcEnd)
        return -1;

    uint8_t trackSize = (uint8_t) *(src++);
    uint8_t trackStatus = (uint8_t) *(src++);

    if (trackSize < 2)
        return -1;

    trackSize -= 2;    // skip size and status fields

    if ((src + trackSize) > srcEnd)
        return -1;

    switch (trackStatus)
    {
        case 0:    // OK
            dst.status = Stub::tsOk;
            if (trackSize >= Stub::MSR_TRACK_BUF_SIZE)
                return -1;
            dst.length = trackSize;
            memcpy(dst.data, src, trackSize);
            src += trackSize;
            break;
        case 1:    // No data
            dst.status = Stub::tsNoData;
            dst.length = 0;
            break;
        default:
            dst.status = Stub::tsError;
            dst.length = 0;
            break;
    }
    dst.data[dst.length] = 0;
    return 0;
}

int StubVerix::readMsr(MSRData& data) const
{
    int res = -1;

    if (card_pending() == 1)
    {
        char buf[512] = { 0 };
        res = ::read(m_msrHandle, buf, sizeof(buf));

        //DBGF_TRACE("read() returned %d", res);

        if (res > 0)
        {
            //LOGAPI_HEXDUMP_TRACE("MSR packet", buf, res);

            char* pStart = buf;
            char* pEnd = buf + res;    // 1st byte after the end of the packet

            res = copyTrack(pStart, pEnd, data.track1);
            //DBGF_TRACE("copyTrack() returned %d", res);
            if (!res)
            {
                res = copyTrack(pStart, pEnd, data.track2);
                //DBGF_TRACE("copyTrack() returned %d", res);
            }
            if (!res)
            {
                res = copyTrack(pStart, pEnd, data.track3);
                //DBGF_TRACE("copyTrack() returned %d", res);
            }
        }
        else
            res = -1;
    }

    return res;
}

bool StubVerix::fileExists(const char* fname) const
{
    int x = dir_get_attributes(fname);
    //DBGF_TRACE("dir_get_attributes(%s) = %d", fname, x);
    return (x != -1);
}

} /* namespace platform */
#endif
