/*
 * File: AboutViewController.cpp
 * Creation Date: 08/12/2014
 * Author: Manoj Gupta
 *
 */

#ifdef _VRXEVO
#include <svc_net.h>
#endif

#include <string.h>
#include <string>
#include <sec/libseccmd.h>
#include <sysinfo/sysinfo.h>


#include <log/liblog.h>
#include <html/gui.h>

#include "AboutViewController.h"
#include "Framework\Core\PlatformSpecific\EventNames.h"
#include "Framework\Presentation\UI\Translation.h"
#include "Framework\Presentation\UI\UIDefines.h"
#include "Framework\AppComponents\Config\ConfigSQLite\ConfigManager.h"
#include "Framework\AppComponents\Config\keys.h"
#include "Framework\Core\Utilities\component_info.h"

//#include "Framework\AppComponents\Acquirer\SPSAcquirer\SPSAcquirer.h"


#include "Framework\Core\Utilities\string_utils.h"
#include "Framework\Core\Utilities\ApplicationUtils.h"

#ifdef _VOS
#include <platforminfo_api.h>
#endif

const std::string AboutViewController::viewID = "AboutViewId";

using namespace std;
using namespace AboutViewControllerNS;

AboutViewController::AboutViewController() :
    BViewController(view_controller::vcIDAboutVC) {
    init();
}

void AboutViewController::init() {

    generic::ScrollGridView *view = new generic::ScrollGridView(viewID);
    view->setCancelRetcode(VC_EVT_RET_CANCEL);

    view->setNextPageRetcode(VC_EVT_RET_NEXT_PAGE_BUTTON);
    view->setTitle(tr(UI_STR_ABOUT));
    view->setPrevPageRetcode(VC_EVT_RET_PREV_PAGE_BUTTON);
    addView(view->getID(), view);
    setActiveView(view);

    int retValue = -1;
    enum com_ErrorCodes comErrno;
    retValue = com_GetDevicePropertyInt(COM_PROP_SUPP_INTERFACES, &m_SupportedCommsInterfaces, &comErrno);
    LOGF_ERROR("retValue: %d %d %d", retValue, m_SupportedCommsInterfaces, comErrno);
    FetchApplicationParameters();
    FetchGprsParameters();
    FetchBatteryParameters();
    FetchModuleInfo();
   	//FetchNetworkInfo();
   	FetchPlatformInfo();
   	FetchDialInfo();

    this->eventMask = EVENT_USER;

}

AboutViewController::~AboutViewController() {
    // view will be removed by parent
}

int AboutViewController::handleUIEvent(int retcode) {
    int returnVal = ContinueExecution;

    switch (retcode) {
    // System values
    case VC_EVT_RET_WAIT_TIMEOUT:
        LOGF_ERROR("handleUIEvent skip this event (do nothing)");
        break;
    case VC_EVT_RET_TIMEOUT: {
        setReturnType(VC_EVT_RET_TIMEOUT);
        returnVal = TerminateExecution;
        break;
    }
    case VC_EVT_RET_BACK_BUTTON:
    case VC_EVT_RET_CANCEL: {
        LOGF_ERROR("handleUIEvent: Back or Cancel button has been pressed");
        setReturnType(VC_EVT_RET_BACK_BUTTON);
        if (retcode == VC_EVT_RET_CANCEL) {
            setReturnType(VC_EVT_RET_CANCEL);
        }

        returnVal = TerminateExecution;
        break;
    }
    case VC_EVT_RET_NEXT_PAGE_BUTTON:
        scheduleNextPageView();
        break;
    case VC_EVT_RET_PREV_PAGE_BUTTON:
        schedulePrevPageView();
        break;
    default: {
        LOGF_ERROR("handleUIEvent unexpected retcode. refreshing...");
        scheduleRefreshView();
    }
    }

    return returnVal;
}

generic::ScrollGridView *AboutViewController::GetCurrentView() {
    BaseView *bview = this->getView(viewID);
    generic::ScrollGridView *view = dynamic_cast<generic::ScrollGridView *> (bview);
    return view;
}

void AboutViewController::FetchApplicationParameters() {

    generic::ScrollGridView *view = GetCurrentView();

    // Get the software version
    std::string version = "";
    utility::component_info::getVersion(version, utility::component_info::vcSoftwareVersion);

    std::string appVer = utility::ApplicationUtils::GetAppVer();
    view->addKeyValue(tr(UI_STR_AFC_APP_VER), appVer);

    // Get the build number
    std::string bldNumber = "";
    utility::component_info::getVersion(bldNumber, utility::component_info::vcAppBuildNumber);
    version += ("." + bldNumber);
    view->addKeyValue(tr(UI_STR_AFC), version);

    // Get the build date
    std::string bldDate = "";
    utility::component_info::getVersion(bldDate, utility::component_info::vcAppBuildDate);
    view->addKeyValue(tr(UI_STR_BUILD_DATE), bldDate);

    // Get the model name of the device
    view->addKeyValue(tr(UI_STR_DEVICE_MODEL_NAME), GetSysDataStr(vfisysinfo::SYS_PROP_HW_MODEL_NAME));

    // Get the serial number of the device
    view->addKeyValue(tr(UI_STR_SERIAL_NUMBER), GetSysDataStr(vfisysinfo::SYS_PROP_HW_SERIALNO));

#if 0
    // Get the PPID
    std::string spsPPID = "";
    int result;
    if ((result = SPSAcquirer::GetPPID(spsPPID)) != SUCCESS)
    {
    	LOGF_ERROR("Unable to fetch the ppid, error [%d]", result);
    }

    view->addKeyValue(tr(UI_STR_PPID), spsPPID);
#endif
    LOGF_ERROR("End of the parameter fetch");
}

std::string AboutViewController::GetSysDataStr(vfisysinfo::SYSPropertyString prop) {
    std::string sysStr;

    char szSysStr[maxSysStrLen + 1];
    memset(szSysStr, 0, sizeof(szSysStr));

    LOGF_ERROR("Sys string property = [%d]", prop);

    int retval = vfisysinfo::sysGetPropertyString(prop , szSysStr, sizeof(szSysStr) - 1);

    // The below forceful termination is done to ensure that the string is a valid NULL-terminated one.
    szSysStr[sizeof(szSysStr) - 1] = 0;

    if (retval == vfisysinfo::SYS_ERR_OK) {
        sysStr = szSysStr;
    }

    LOGF_ERROR("Sys data str = %s", szSysStr);

    return sysStr;
}

void AboutViewController::FetchBatteryParameters() {
    int batteryPresent = 0;
    int result = vfisysinfo::sysGetPropertyInt(vfisysinfo::SYS_PROP_BATTERY_AVAILABLE, &batteryPresent);
    LOGF_ERROR("return = [%d], batteryPresent = [%d]", result, batteryPresent);
    if (batteryPresent != 1) {
        return;
    }

    generic::ScrollGridView *view = GetCurrentView();

    std::string serialno = "";
    result = vfisysinfo::sysGetPropertyString(vfisysinfo::SYS_PROP_BATTERY_SERIALNO, serialno);
    LOGF_ERROR("return = [%d], serialno = [%s]", result, serialno.c_str());
    view->addKeyValue(tr(UI_STR_BATTERY_SERIAL_NUM), serialno);

    int fullCharge = 0;
    result = vfisysinfo::sysGetPropertyInt(vfisysinfo::SYS_PROP_BATTERY_CAPACITY, &fullCharge);
    LOGF_ERROR("return = [%d], fullCharge = [%d]", result, fullCharge);
    view->addKeyValue(tr(UI_STR_BATTERY_FULL_CHARGE), utility::inttostr(fullCharge) + " mAH");

    int chargelevel = 0;
    result = vfisysinfo::sysGetPropertyInt(vfisysinfo::SYS_PROP_BATTERY_CHARGE_LEVEL, &chargelevel);
    LOGF_ERROR("return = [%d], chargelevel = [%d]", result, chargelevel);
    view->addKeyValue(tr(UI_STR_BATTERY_REMAINING), utility::inttostr(chargelevel) + "%");

    int voltage = 0;
    result = vfisysinfo::sysGetPropertyInt(vfisysinfo::SYS_PROP_BATTERY_VOLTAGE, &voltage);
    LOGF_ERROR("return = [%d], voltage = [%d]", result, voltage);
    view->addKeyValue(tr(UI_STR_BATTERY_VOLTAGE), utility::inttostr(voltage) + " mV");
}

void AboutViewController::FetchGprsParameters() {
    if(!(m_SupportedCommsInterfaces & COM_GPRS || m_SupportedCommsInterfaces & COM_UMTS)) {
        LOGF_ERROR("not a mobile device");
        return;
    }

    enum com_ErrorCodes comErrno;
    generic::ScrollGridView *view = GetCurrentView();

    // Check that the SIM is present
    int simPresent = -1;
    comErrno = (com_ErrorCodes)-1;
    int result = com_GetDevicePropertyInt(COM_PROP_GSM_SIM_PRESENT, &simPresent, &comErrno);
    LOGF_TRACE("sim = [%d], return = [%d], commerr = [%d]", simPresent, result, comErrno);
    if (simPresent != 1) {
        view->addKeyValue(tr(UI_STR_SIM_STATUS), tr(UI_STR_NO_SIM_PRESENT));
        return;
    }

    view->addKeyValue(tr(UI_STR_SIM_STATUS), tr(UI_STR_SIM_PRESENT));

    std::string deviceDataStr = "";

    // Get the name of the network provider
    deviceDataStr = GetDevicePropertyStr(COM_PROP_GSM_HOME_OPERATOR);
    if (deviceDataStr.length() == 0) {
        // Fetch the MCC-MNC code
        deviceDataStr = GetDevicePropertyStr(COM_PROP_GSM_HOME_MCC);
        deviceDataStr += ("-" + GetDevicePropertyStr(COM_PROP_GSM_HOME_MNC));
        deviceDataStr += " (MCC-MNC)";
    }
    view->addKeyValue(tr(UI_STR_SIM_NETWORK), deviceDataStr);

    // Get IMSI
    view->addKeyValue(tr(UI_STR_SIM_IMSI), GetDevicePropertyStr(COM_PROP_GSM_IMSI));

    // Get IMEI
    view->addKeyValue(tr(UI_STR_SIM_IMEI), GetDevicePropertyStr(COM_PROP_GSM_IMEI));

    // Get the RAT 3G/2G
    int rat = -1;
    std::string ratType = "";
    comErrno = (com_ErrorCodes)-1;
    result = com_GetDevicePropertyInt(COM_PROP_RADIO_ACCESS_TECH, &rat, &comErrno);
    LOGF_ERROR("rat = [%d], return = [%d], commerr = [%d]", rat, result, comErrno);
    if (COM_GPRS_ACT_2G == rat) {
        ratType = "2G";
    }
    else if (COM_GPRS_ACT_3G == rat) {
        ratType = "3G";
    }
    view->addKeyValue(tr(UI_STR_SIM_RAT), ratType);

    // Get the Frequency
    int freq = -1;
    comErrno = (com_ErrorCodes)-1;
    result = com_GetDevicePropertyInt(COM_PROP_GSM_FREQ, &freq, &comErrno);
    LOGF_ERROR("freq = [%d], return = [%d], commerr = [%d]", freq, result, comErrno);

    view->addKeyValue(tr(UI_STR_SIM_FREQ), utility::inttostr(freq) + " MHz");

    // Get the RSSI strength
    int rssi = -1;
    comErrno = (com_ErrorCodes)-1;
    result = com_GetDevicePropertyInt(COM_PROP_GSM_SIGNAL_RSSI, &rssi, &comErrno);
    LOGF_ERROR("rssi = [%d], return = [%d], commerr = [%d]", rssi, result, comErrno);

    view->addKeyValue(tr(UI_STR_SIM_SIGNAL_STRENGTH), utility::inttostr(rssi) + " RSSI");
}

std::string AboutViewController::GetDevicePropertyStr(com_DeviceProperityString prop) {
    enum com_ErrorCodes comErrno = (com_ErrorCodes)-1;
    char deviceDataStr[100];
    int result;
    std::string returnStr = "";

    memset(deviceDataStr, 0, sizeof(deviceDataStr));
    comErrno = (com_ErrorCodes)-1;
    result = com_GetDevicePropertyString(prop, deviceDataStr, sizeof(deviceDataStr), &comErrno);
    LOGF_ERROR("prop = [%d], propStr = [%s], return = [%d], commerr = [%d]", prop, deviceDataStr, result, comErrno);
    deviceDataStr[sizeof(deviceDataStr) - 1] = 0;

    if (result == 0) {
        returnStr = deviceDataStr;
    }

    return returnStr;
}

void AboutViewController::FetchModuleInfo() {
	generic::ScrollGridView *pView = GetCurrentView();

	/* get the SEC version */
	std::string SECVersion = "";
	uint8_t errCode = 0;

	const int secVerSectionCount = 3;
	const int apiVerPosition = 0;
	const int compVerPosition = 1;
	const int hostVerPosition = 2;

	int result = com_verifone_seccmd::Sec_GetVersions(&SECVersion, &errCode);
	LOGF_ERROR("Sec_GetVersions return = [%d], err_code = [%d]", result, errCode);

	DBGF_TRACE("Sec_GetVersions secVersion = [%s]", SECVersion.c_str());
	// The security versions will be in the following format
	// API:MAJOR.MINOR.BUILD;SC:MAJOR.MINOR.BUILD;HOSTIDn:name_n.vso;...;HOSTIDm:name_m.vso;
	//
	// So split the string with ";" as delimiter
	std::vector<std::string> secVec = utility::SplitString(SECVersion,
			utility::STRUTILS_SEMICOLON_CHAR);

	std::string SEC_VERSION;
	if (secVec.size() >= secVerSectionCount) {
		// Get the SC value
		std::string scVal = "";
		if (utility::GetSubString(secVec[compVerPosition], utility::STRUTILS_COLON_CHAR, 1, scVal)) {
		   infoTable[ABOUT_SEC_VERSION] = scVal;
		}
	}
	else {
		infoTable[ABOUT_SEC_VERSION] = SECVersion;

	}
		SEC_VERSION = infoTable[ABOUT_SEC_VERSION];
		pView->addKeyValue("Security Version", SEC_VERSION);

}

void AboutViewController::FetchPlatformInfo() {
	generic::ScrollGridView *pView = GetCurrentView();
	std::string OSVersion = "";
	const int osVerPosition = 0;
	const int eosVerPosition = 1;
	const int osVerSectionCount = 1;
	std::string ABOUT_OS_VERSION;
	std::string ABOUT_EOS_VERSION;
	std:string OS_VERSION;
	int result = vfisysinfo::sysGetPropertyString(vfisysinfo::SYS_PROP_OS_VERSION, OSVersion);
	LOGF_ERROR("sysGetPropertyString return = [%d], OS Version = [%s]", result, OSVersion.c_str());

    std::string eosVersion = "";
    std::vector<std::string> verVec = utility::SplitString(OSVersion, utility::STRUTILS_SEMICOLON_CHAR);

    if (verVec.size() > osVerSectionCount) {
    	OSVersion = verVec[osVerPosition];

        eosVersion = verVec[eosVerPosition];
    }

	pView->addKeyValue(tr(UI_STR_OS_VERSION), OSVersion);
	if(eosVersion != "") {
		pView->addKeyValue("EOS Version", eosVersion);
	}
}

void AboutViewController::FetchDialInfo() {

}

