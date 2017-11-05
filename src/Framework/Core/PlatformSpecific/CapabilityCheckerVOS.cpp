#ifdef _VOS
#include "CapabilityCheckerVOS.h"

extern "C"
{
#include <platforminfo_api.h>
}
#include <cstring>
#include <log/liblog.h>

namespace platform
{

    const char* VX520Model = "VX520";

    const char* VX820Model = "VX820";

    const char* MX9Model = "Razor";

    const char* VX675Model = "VX675";

    const char* P400Family = "P400";

    const char* F200Family = "F200";

    std::string CapabilityCheckerVOS::getDeviceName() const
    {
        unsigned long size;
        static char modelID[PI_CIB_MODEL_ID_SIZE];
        if (modelID[0])
        return modelID;

        if (platforminfo_get(PI_CIB_MODEL_ID_STR, modelID, sizeof(modelID), &size) != PI_OK)
        strcpy(modelID, "unknown");

        int i;
        for (i = 0; modelID[i] && modelID[i] != ' '; i++)
        ;
        modelID[i] = 0;

        return std::string(modelID);
    }

    bool CapabilityCheckerVOS::hasInternalPrinter() const
    {
        return (getCapabilities() & common::INTERNAL_PRINTER) != 0;
    }

    bool CapabilityCheckerVOS::hasColorScreen() const
    {
        return (getCapabilities() & common::COLOR_SCREEN) != 0;
    }

    bool CapabilityCheckerVOS::hasMagstripeReader() const
    {
        return (getCapabilities() & common::MAGSTRIPE_READER) != 0;
    }

    bool CapabilityCheckerVOS::hasTouchScreen() const
    {
        return (getCapabilities() & common::TOUCH_SCREEN) != 0;
    }

    bool CapabilityCheckerVOS::hasPhysicalLEDs() const
    {
        PI_ctls_info_st info;
        unsigned long size;
        std::string device_name = getDeviceName();
        DBGF_TRACE("device_name %s", device_name.c_str());

        if (device_name == VX820Model)
            return false;

        if ((device_name == VX520Model) && hasColorScreen())
            return false;

        if (device_name == VX675Model)
            return false;

        if (device_name == MX9Model)
        {
            if(platforminfo_get(PI_CTLS_INFO,&info,sizeof(info),&size)==PI_OK)
            {
                if(info.config_id == 0x40)
                    return false;
                //else    //0x32
                //    return true;
            }
        }

        DBGF_TRACE("comparing %s with %s only %d chars", device_name.c_str(), P400Family, strlen(P400Family));
        if (device_name.compare(0, strlen(P400Family), P400Family) == 0)
        {
            DBGF_TRACE("device is P400 family");
            return false;
        }

        DBGF_TRACE("comparing %s with %s only %d chars", device_name.c_str(), F200Family, strlen(F200Family));
        if (device_name.compare(0, strlen(F200Family), F200Family) == 0)
        {
            DBGF_TRACE("device is F200 family");
            return false;
        }


        return true;
    }

    bool CapabilityCheckerVOS::isEthernetUp() const
    {
        PI_ethernet_info_st info;
        unsigned long size;
        bool res = false;
        if(platforminfo_get(PI_ETHERNET_INFO, &info, sizeof(info), &size)==PI_OK)
        {
            res = (info.link_up == 1);
        }
        return res;
    }

    unsigned int CapabilityCheckerVOS::getCapabilities() const
    {
        int res_caps = 0;
        long unsigned int rsize = 0;

        PI_display_info_st display_info;
        platforminfo_get(PI_DISPLAY_INFO, &display_info, sizeof(display_info), &rsize);
        if (display_info.color)
        res_caps |= common::COLOR_SCREEN;

        PI_printer_info_st printer_info;
        platforminfo_get(PI_PRINTER_INFO, &printer_info, sizeof(printer_info), &rsize);
        if (printer_info.exist)
        res_caps |= common::INTERNAL_PRINTER;

        PI_msr_info_st msr_info;
        platforminfo_get(PI_MSR_INFO, &msr_info, sizeof(msr_info), &rsize);
        if (msr_info.exist)
        res_caps |= common::MAGSTRIPE_READER;

        PI_touch_screen_info_st touch_screen_info;
        platforminfo_get(PI_TOUCH_SCREEN_INFO, &touch_screen_info, sizeof(touch_screen_info), &rsize);
        if (touch_screen_info.exist)
        res_caps |= common::TOUCH_SCREEN;
        PI_ctls_info_st ctls_info;
        platforminfo_get(PI_CTLS_INFO, &ctls_info, sizeof(ctls_info), &rsize);
        if(ctls_info.exist)
        res_caps |= common::CTLS_SUPPORT;

        return res_caps;
    }

} /* namespace platform */
#endif
