#ifdef _VOS
#include "StubVOS.h"

#include <unistd.h>
#include <sys/stat.h>
#include <locale.h>
#include <libintl.h>
#include <string.h>
#include <fcntl.h>
#include <cstdio>
#include <string>

#include <msrDevice.h>
#include <log/liblog.h>
#ifdef _VATS
#include <vats/atslib.h>
#endif

namespace platform
{


StubVOS::StubVOS()
{
}

std::string StubVOS::getPathToPersistentData() const
{
    return std::string("flash/");
}

void StubVOS::sleep(int time) const
{
    ::usleep(time * 1000);

}

int StubVOS::openMsr() const
{
    int res = ::msrOpen(O_RDONLY | O_NONBLOCK, NULL);

    DBGF_TRACE("msrOpen() has returned %d", res);

    if (res == 0)
    {
        // read out whatever is in the buffer to avoid ghost swipe
        char bogus[512] = { 0 };
        ::msrRead(bogus, sizeof(bogus));
    }

    return res;
}

int StubVOS::closeMsr() const
{
    return ::msrClose();
}

static void copyTrack(const ::MSR_TRACK_DATA& src, Stub::MSRTrackData& dst)
{
    DBGF_TRACE("MSR track: status=%d, len=%d", (int)src.ucStatus, (int)src.ucCount);
    LOGAPI_HEXDUMP_TRACE("MSR track raw", src.cpData, src.ucCount);

    switch (src.ucStatus)
    {
        case ::TE_NO_ERRORS:
            dst.status = Stub::tsOk;
            dst.length = src.ucCount;

            // trim sentinel characters, if any

            if ((src.ucCount > 0) && ((src.cpData[0] == '%') || (src.cpData[0] == ';')))
            {
                memmove(dst.data, src.cpData + 1, src.ucCount);
                dst.length--;
            }
            if ((dst.length > 0) && (dst.data[dst.length - 1] == '?'))
            {
                dst.length--;
            }
            break;
        case ::TE_NO_DATA_ON_TRACK:
            dst.status = Stub::tsNoData;
            dst.length = 0;
            break;
        default:
            dst.status = Stub::tsError;
            dst.length = 0;
            break;
    }
    dst.data[dst.length] = 0;
}

int StubVOS::readMsr(MSRData& data) const
{
    ::MSR_DATA msrData;
    memset(&msrData, 0, sizeof(msrData));

    msrData.stTrack1.ucCount = sizeof(data.track1.data);
    msrData.stTrack1.cpData = data.track1.data;
    msrData.stTrack2.ucCount = sizeof(data.track2.data);
    msrData.stTrack2.cpData = data.track2.data;
    msrData.stTrack3.ucCount = sizeof(data.track3.data);
    msrData.stTrack3.cpData = data.track3.data;

    int res = ::msrStructured(&msrData);

    DBGF_TRACE("msrStructured() returned %d", res);
    if (res == 0)
    {
        copyTrack(msrData.stTrack1, data.track1);
        copyTrack(msrData.stTrack2, data.track2);
        copyTrack(msrData.stTrack3, data.track3);
    }
    
    return res;
}

bool StubVOS::fileExists(const char* fname) const
{
    int x = access(fname, F_OK);
    DBGF_TRACE("access(%s) = %d", fname, x);
    return (x == 0);
}

} /* namespace platform */
#endif
