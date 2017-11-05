#ifdef _VRXEVO
#include "CapabilityCheckerVerix.h"

#include <cstring>
#include <ceif.h>
#include <svc.h>
#include <html/gui.h>

namespace platform
{

const char* VX520Model = "VX520";

const char* VX820Model = "VX820";

const char* MX9Model = "Razor";

const char* VX675Model = "VX675";

std::string CapabilityCheckerVerix::getDeviceName() const
{
    char modelID[20] = { 0 };
    std::string res;


    if(!SVC_INFO_MODELNO(modelID))
    {
        int i ;
        for (i = 0; modelID[i] && modelID[i] != ' '; i++)
               ;
               modelID[i] = 0;


        res = modelID;
    }
    else
    {
        res = "unknown";
    }

    return res;
}

bool CapabilityCheckerVerix::hasInternalPrinter() const
{
    if(getDeviceName() == VX820Model)
    {
        if(get_usb_device_bits() & (UDB_IBHUB|UDB_COM4))
        /* presence of the VID/PID Hub indicates that VX 820 is connected
        to a DUET base station (see documentation). Note: Other functions
        like SVC_INFO_USB_BITS() are not working or not available in SDK. */
        {
            return true;
        }
    }
    return (getCapabilities() & common::INTERNAL_PRINTER) != 0;
}

bool CapabilityCheckerVerix::hasColorScreen() const
{
    return (getCapabilities() & common::COLOR_SCREEN) != 0;
}

bool CapabilityCheckerVerix::hasMagstripeReader() const
{
    return (getCapabilities() & common::MAGSTRIPE_READER) != 0;
}

bool CapabilityCheckerVerix::hasTouchScreen() const
{
    return (getCapabilities() & common::TOUCH_SCREEN) != 0;
}

bool CapabilityCheckerVerix::hasPhysicalLEDs() const
{
    // As there is no CTLS support on Verix - this function is only
    // for compatibility and has no effect
    return false;
}

bool CapabilityCheckerVerix::isEthernetUp() const
{
    bool res = false;
    stNIInfo info_array[10];
    memset(info_array, 0, sizeof(info_array));

    unsigned int count = 0;
    if(!ceGetNWIFInfo(info_array,sizeof(info_array), &count))
    {
        for(unsigned int i = 0; i < count; i++)
        {
            // 1 - ETH
            if(info_array[i].niDeviceDriverType == 1)
            {
                //1 - running, 2 - ready
                res =  (info_array[i].niRunState == 1);
            }
        }
    }
    return res;
}

unsigned int CapabilityCheckerVerix::getCapabilities() const
{
    int res_caps = 0;
    int mask = SVC_INFO_PRESENT();
    char buf;
    int val;

    //get_display_color won't work,
    //as console is not owned by RefApp
    //TODO: carry it out of the platform:: code, because it is a part of ADK now
    vfigui::uiGetPropertyInt(vfigui::UI_DEVICE_SUPPORTS_COLOR_DISPLAY, &val);
    if(val == 1)
        res_caps |= common::COLOR_SCREEN;

    SVC_INFO_PRNTR(&buf);
    if ((buf > '0') && (buf <= '9'))
        res_caps |= common::INTERNAL_PRINTER;

    SVC_INFO_MAG(&buf);
    if (buf != 0)
        res_caps |= common::MAGSTRIPE_READER;

    if ((mask & INFO_PRES_BARCODE) != 0)
        res_caps |= common::BARCODE_READER;

    if ((mask & INFO_PRES_TOUCH) != 0)
        res_caps |= common::TOUCH_SCREEN;

    return res_caps;
}

} /* namespace platform */
#endif
