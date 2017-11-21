/*
 * OutOfBoxViewController.cpp
 *
 *  Created on: 24-Apr-2014
 *      Author: vinnoth_k1
 */
#ifdef _VRXEVO
#include <svc_net.h>
#endif

#include <sec/sec.h>
#include <log/liblog.h>
#include <html/gui.h>
#include <com/libcom.h>
#include <sysinfo/sysinfo.h>

#include "OutOfBoxViewController.h"

#include "Framework\Core\PlatformSpecific\EventNames.h"
#include "Framework\Presentation\UI\UIDefines.h"
#include "Framework\Presentation\UI\Translation.h"


#include "AlertMessageViewController.h"
#include "HostIPConfigViewController.h"

#include "HostIPConfigViewController.h"
#include "StaticIPConfigViewController.h"
#include "GprsConfigViewController.h"
#include "NIIViewController.h"
#include "WifiConfigViewController.h"

#include "Framework\Presentation\Views\AlertImageView.h"
#include "Framework\Presentation\Views\ButtonsView.h"
#include "Framework\Presentation\Views\InputView.h"

#include "Framework\AppComponents\AppComponents.h"
#include "Framework\Presentation\Views\ButtonListView.h"
#include "Framework\Presentation\Views\TextInputView.h"

enum OutOfBox {

    TERMINAL_SETUP_REQUIRED = 0,
    TERMINAL_ID_ENTERED,
    DIAL_SELECTED,
    STATIC_SELECTED,
    DHCP_SELECTED,
    ETHERNET_SELECTED,
    WIFI_SELECTED,
    GPRS_SELECTED,
    NII,

    CLEAR,
    RETURN,
    CLEAR_SINGLE_CHAR,
    CANCEL_OOB // Temporary
};

const std::string TerminalSetupViewId = "TerminalSetupViewId";
const std::string TerminalIdViewId = "TerminalIdViewId";
const std::string SelectCommsViewId = "SelectCommsViewId";
const std::string EthernetSettingsViewId = "EthernetSettingsViewId";
const std::string mainTimeoutTimerId = "OutOfBoxTimerId";

const std::string NUMS_INPUT = "0123456789";

OutOfBoxViewController::OutOfBoxViewController(bool bCancellable) : MenuViewController(view_controller::vcIDOutOfBox) {

    m_TimeoutSec = 0;
    noTimeoutValue = -1;

	m_SupportedCommsInterfaces = 0;
	enum com_ErrorCodes comErrno;
	int retValue = com_GetDevicePropertyInt(COM_PROP_SUPP_INTERFACES, &m_SupportedCommsInterfaces, &comErrno);
    DBGF_TRACE("OOB::supported interfaces: %d, err %d", m_SupportedCommsInterfaces, retValue);

	m_bCompleted = false;
	m_bCancellable = bCancellable;
}

void OutOfBoxViewController::init() {

	initTerminalSetupRequired();
	initGetTerminalId();
	initSelectComms();
	initEthernetSettings();
    DBGF_TRACE("OutOfBoxViewController::init complete");

	setActiveViewByName(TerminalSetupViewId);

    this->eventMask = EVENT_USER;

}



OutOfBoxViewController::~OutOfBoxViewController() {
    //IdleEngine::getInstance()->cancelTimer(mainTimeoutTimerId);
}

int OutOfBoxViewController::handleNetworkUpEvent() {
    DBGF_TRACE("handleNetworkUpEvent: Network Up event received.");
    if(isMobileDevice()) {
    	generic::AlertImageView *view = dynamic_cast<generic::AlertImageView *> (getView(TerminalSetupViewId));
        if (view != NULL) {
            std::string str = GetDeviceCommunicationParameters();
            view->UpdateKeyValue("sim", str);
            DBGF_TRACE("handleNetworkUpEvent: comm str = [%s]", str.c_str());
        }
    }
    scheduleRefreshView();
    return ContinueExecution;
}

int OutOfBoxViewController::handleMenuEvent(int retcode) {
    bool OOBRequired = false;
    bool getNII = false;
    std::string mediaType;
    int returnCode = ContinueExecution;
	int retType = VC_EVT_RET_VALUE;

    switch (retcode) {
        case VC_EVT_RET_WAIT_TIMEOUT:
            LOGF_ERROR("handleUIEvent Work around: skip this event (do nothing)");
            break;

        case VC_EVT_RET_TIMEOUT:
            setActiveViewByName(TerminalSetupViewId);
            scheduleRefreshView();
			break;
        case RETURN: //cancel
			DBGF_TRACE("OOB Cancel");
			retType = VC_EVT_RET_CANCEL;
            break;

        case ETHERNET_SELECTED:
        	mediaType = MEDIA_ETHERNET;
			AppComponents::getInstance()->getNetworkProfile()->SetCurrentMedia(mediaType.c_str());
            setActiveViewByName(EthernetSettingsViewId);
            scheduleRefreshView();
        	break;

        case TERMINAL_ID_ENTERED: {
            BaseView *view = getActiveView();
            if(view) {
                std::string data = dynamic_cast<presentation::TextInputView*> (view)->getDataStr();
                if(data.size() != 8) {
                    generic::AlertMessageViewController::displayWarning(tr(UI_STR_TERMINAL_SETUP), tr(UI_STR_INVALID_TERMINAL_ID));
                    scheduleRefreshView();
                    break;
                }
				AppComponents::getInstance()->getNetworkProfile()->SetTerminalID(data.c_str());
                setActiveViewByName(SelectCommsViewId);
            }
        }
        break;

        case STATIC_SELECTED: {
			AppComponents::getInstance()->getNetworkProfile()->SetDHCPEnabled("0");

			
            StaticIPConfigViewController staticConfigVC;
            staticConfigVC.setTitle(tr(UI_STR_TERMINAL_SETUP));
            staticConfigVC.init();
            staticConfigVC.execute();

			retType = staticConfigVC.getReturnType();
            if(retType != VC_EVT_RET_VALUE)
				break;

            // There should not be a break statement here as the IP and port settings for static
            // will be prompted through DHCP
        }
        case DHCP_SELECTED: {
			AppComponents::getInstance()->getNetworkProfile()->SetDHCPEnabled("1");

            HostIPConfigViewController hostIPConfigVC;
            hostIPConfigVC.setTitle(tr(UI_STR_TERMINAL_SETUP));
            hostIPConfigVC.init();
            hostIPConfigVC.execute();

			retType = hostIPConfigVC.getReturnType();
            if(retType != VC_EVT_RET_VALUE)
				break;
            else
                getNII = true;

        }
            break;

        case GPRS_SELECTED: {
        	mediaType = MEDIA_GPRS;
			AppComponents::getInstance()->getNetworkProfile()->SetCurrentMedia(mediaType.c_str());
            HostIPConfigViewController hostIPConfigVC;
            hostIPConfigVC.setTitle(tr(UI_STR_TERMINAL_SETUP));
            hostIPConfigVC.init();
            hostIPConfigVC.execute();

			retType = hostIPConfigVC.getReturnType();
            if(retType != VC_EVT_RET_VALUE)
				break;

			GprsConfigViewController gprsConfigVC;
            gprsConfigVC.setTitle(tr(UI_STR_TERMINAL_SETUP));
            gprsConfigVC.init();
            gprsConfigVC.execute();

			retType = gprsConfigVC.getReturnType();
			if(retType != VC_EVT_RET_VALUE)
					break;
            else
                getNII = true;
        }
            break;

        case WIFI_SELECTED:
        {
        	mediaType = MEDIA_WIFI;
			AppComponents::getInstance()->getNetworkProfile()->SetCurrentMedia(mediaType.c_str());

            HostIPConfigViewController hostIPConfigVC;
			hostIPConfigVC.setTitle(tr(UI_STR_TERMINAL_SETUP));
			hostIPConfigVC.init();
            hostIPConfigVC.execute();

            if(hostIPConfigVC.getReturnType() != VC_EVT_RET_VALUE)
            {
                retType = VC_EVT_RET_CANCEL;
                break;
            }

            WifiConfigViewController wifiConfigVC;
            wifiConfigVC.init();
            wifiConfigVC.execute();

			DBGF_TRACE("WifiConfigViewController DONE %d", wifiConfigVC.getReturnType());

            if(wifiConfigVC.getReturnType() != VC_EVT_RET_VALUE)
			{
				retType = VC_EVT_RET_CANCEL;
			}
            else
			{
				m_bCompleted = true;

				AppComponents::getInstance()->getNetworkProfile()->ApplyCurrentProfile();

				setReturnType(VC_EVT_RET_VALUE);
				returnCode = TerminateExecution;

			}

        }
        break;

		case VC_EVT_RET_CLEAR: {
			presentation::TextInputView *textView = dynamic_cast<presentation::TextInputView*> (getActiveView());
			if(textView) {
				textView->handleSingleCharClear();
				scheduleRefreshView();
			}

			break;
		}

        default: {
            DBGF_TRACE("handleUIEvent unexpected retcode. refreshing...");
            scheduleRefreshView();
        }
    }

	if(getNII) {
		NIIViewController niiVC;
		niiVC.setTitle(tr(UI_STR_TERMINAL_SETUP));
		niiVC.init();
		niiVC.execute();
		retType = niiVC.getReturnType();
		if(retType == VC_EVT_RET_VALUE) {
			m_bCompleted = true;

			AppComponents::getInstance()->getNetworkProfile()->ApplyCurrentProfile();

			setReturnType(VC_EVT_RET_VALUE);
			returnCode = TerminateExecution;
		}

	}

	if(retType == VC_EVT_RET_CANCEL) {
		if(m_bCancellable) {
			returnCode = TerminateExecution;
		}
		else {
			setActiveViewByName(TerminalSetupViewId);
			scheduleRefreshView();
			returnCode = ContinueExecution;
		}
	}


    return returnCode;
}


int OutOfBoxViewController::handleTimerEvent(long timerHandle) {
    DBGF_TRACE("OOB handleTimerEvent: empty handler for %ld timer", timerHandle);
    return ContinueExecution ;
}

void OutOfBoxViewController::initEthernetSettings() {
	presentation::ButtonListView *limitedView = new presentation::ButtonListView(EthernetSettingsViewId);
	limitedView->SetTimeoutInMillisecs(-1);

	addView(limitedView->getID(), limitedView);
	limitedView->setTitle(tr(UI_STR_TERMINAL_SETUP));
	limitedView->setHeader(tr(UI_STR_SELECT_IP_ADDRESS));
	//limitedView->setStyle(generic::LIMITED_LIST_STYLE);
	limitedView->setBackRetcode(CLEAR);
	limitedView->setCancelRetcode(RETURN);
	generic::Button b1(tr(UI_STR_DHCP), DHCP_SELECTED);
	limitedView->addButton(b1);

	generic::Button b2(tr(UI_STR_FIXED), STATIC_SELECTED);
	limitedView->addButton(b2);
	
	//doDHCP();
}


void OutOfBoxViewController::initGetTerminalId() {
	presentation::TextInputView *pView = new presentation::TextInputView();
	pView->SetTimeoutInMillisecs(-1);

	vfigui::uiSetPropertyString(vfigui::UI_PROP_THOUSANDS_SEPARATOR, "");
	pView->setMaxSize(8);
	pView->setInputPrecision(0);
	pView->setInputDataType(presentation::INPUT_NUMBERS);
	pView->setPlaceholder(generic::placeholderTerminalID);

	std::string terminalID = "";
	terminalID = AppComponents::getInstance()->getNetworkProfile()->GetTerminalID();
	pView->setDataStr(terminalID);
	addView(TerminalIdViewId, pView);
	setActiveViewByName(TerminalIdViewId);

	pView->setTitle(tr(UI_STR_TERMINAL_SETUP));
	pView->setHeader(tr(UI_STR_TERMINAL_IDENTIFIER));
	pView->setPositiveButtonCaption(tr(UI_STR_NEXT));
	pView->setPositiveButtonRetcode(TERMINAL_ID_ENTERED);
	pView->setClearButtonRetcode(VC_EVT_RET_CLEAR);
	pView->setCancelButtonRetcode(RETURN);
	pView->setBackButtonRetcode(CLEAR);
}

void OutOfBoxViewController::doDHCP() {
	HostIPConfigViewController hostIPConfigVC;
	hostIPConfigVC.setTitle(tr(UI_STR_TERMINAL_SETUP));
	hostIPConfigVC.init();
	hostIPConfigVC.execute();
	if(hostIPConfigVC.getReturnType() != VC_EVT_RET_VALUE)
		setActiveViewByName(TerminalSetupViewId);

	m_si.strHostIP = hostIPConfigVC.getIP();
	m_si.strHostPort = hostIPConfigVC.getPort();
	m_si.useSSL = hostIPConfigVC.getUseSSL();
}

void OutOfBoxViewController::GetSetupInfo(SetupInfo &si) {
	si.strHostIP = m_si.strHostIP;
	si.strHostPort = m_si.strHostPort;
	si.useSSL = m_si.useSSL;
}


void OutOfBoxViewController::initTerminalSetupRequired() {
	std::string keyPPIDInfoTxt;

	generic::AlertImageView *view = new generic::AlertImageView(TerminalSetupViewId);
	view->SetTimeoutInMillisecs(-1);

	view->setTitle(tr(UI_STR_TERMINAL_SETUP));
	view->setHeader(tr(UI_STR_TERMINAL_SETUP_REQUIRED));

	addView(view->getID(), view);
	GetPPIDInfo(keyPPIDInfoTxt);

	if(keyPPIDInfoTxt.empty()) {
		keyPPIDInfoTxt = "No keys available";
	}

	view->setExtraButtonStyle(generic::POSITIVE_BUTTON_STYLE);
	view->setExtraButtonCaption(tr(UI_STR_START));
	view->setExtraButtonRetcode(TERMINAL_SETUP_REQUIRED);
	view->SetTimeoutInMillisecs(noTimeoutValue);

	if(isMobileDevice()) {
		std::string str = GetDeviceCommunicationParameters();
		//view->addKeyValue("sim", "TELSTRA 50501349347515 3G 850MHz 31 RSSI");
		view->addKeyValue("sim", str);
	}

	view->addKeyValue("key", keyPPIDInfoTxt);

	if(IsBatteryPresent()) {
		std::string str = GetBatteryParameters();
		//view->addKeyValue("battery", "BA1342281421 Full Charge 1700 Remaining 85% 1435 Voltage7940");
		view->addKeyValue("battery", str);
	}

	addNavigation(view->getID(), TERMINAL_SETUP_REQUIRED, TerminalIdViewId);
	addBackNavigation(view->getID(), CLEAR);
}

void OutOfBoxViewController::initSelectComms() {
	DBGF_TRACE("Inside initSelectComms");

	presentation::ButtonListView *limitedView = new presentation::ButtonListView(SelectCommsViewId);
	limitedView->SetTimeoutInMillisecs(-1);

	addView(SelectCommsViewId, limitedView);
	limitedView->setBackRetcode(CLEAR);
	limitedView->setCancelRetcode(RETURN);
	limitedView->setTitle(tr(UI_STR_TERMINAL_SETUP));
	limitedView->setHeader(tr(UI_STR_COMMUNICATIONS));


	if((m_SupportedCommsInterfaces & COM_LAN_1) || (m_SupportedCommsInterfaces & COM_LAN_2)) {
		generic::Button b1(tr(UI_STR_ETHERNET), ETHERNET_SELECTED);
		DBGF_TRACE("Adding btn for ethernet");
		limitedView->addButton(b1);
	}

	if((m_SupportedCommsInterfaces & COM_GPRS) || (m_SupportedCommsInterfaces & COM_UMTS)) {
		generic::Button b2(tr(UI_STR_GPRS_3G), GPRS_SELECTED);
		DBGF_TRACE("Adding btn for gprs");
		limitedView->addButton(b2);
	}

/*	if((m_SupportedCommsInterfaces & COM_MODEM) || (m_SupportedCommsInterfaces & COM_ISDN)) {
		generic::Button b3(tr(UI_STR_DIAL), DIAL_SELECTED);
		DBGF_TRACE("Adding btn for dial");
		limitedView->addButton(b3);
	}
	*/

	if(m_SupportedCommsInterfaces & COM_WIFI) {
		generic::Button b4(tr(UI_STR_WIFI), WIFI_SELECTED);
		DBGF_TRACE("Adding btn for wifi");
		limitedView->addButton(b4);
	}


	//addNavigation(view->getID(), ETHERNET_SELECTED, EthernetSettingsViewId);
}

void OutOfBoxViewController::GetPPIDInfo(std::string& keyPPIDInfoTxt) {
	/*
	int result;
	std::string SpsPPID;


	if ((result = SPSAcquirer::GetPPID(SpsPPID)) == SUCCESS)
	{
		keyPPIDInfoTxt = tr(UI_STR_KEYS_LOADED);
		keyPPIDInfoTxt.append("\n");
		keyPPIDInfoTxt.append(tr(UI_STR_PPID));
		keyPPIDInfoTxt.append(SpsPPID);
		return;
	}

	switch(result)
	{
	case RESP_CODE_TAMPERED:
		keyPPIDInfoTxt = tr(UI_STR_KEY_TAMPERED);
		break;
	case RESP_CODE_MISSING_TMK_OR_DUKPT_KEY:
		keyPPIDInfoTxt = tr(UI_STR_KEY_LOAD_ERROR);
		break;
	default: keyPPIDInfoTxt = tr(UI_STR_KEY_STATUS_CHECK_ERROR);
		break;
	}
	*/
	return;
}

bool OutOfBoxViewController::isMobileDevice() {
	if((m_SupportedCommsInterfaces & COM_GPRS) || (m_SupportedCommsInterfaces & COM_UMTS))
		return true;

	return false;
}

bool OutOfBoxViewController::IsBatteryPresent() {
	int batteryPresent = 0;
	int result = vfisysinfo::sysGetPropertyInt(vfisysinfo::SYS_PROP_BATTERY_AVAILABLE, &batteryPresent);
	DBGF_TRACE("OOB: return = [%d], batteryPresent = [%d]", result, batteryPresent);
	if (batteryPresent == 1) {
		return true;
	}
	return false;

}


std::string OutOfBoxViewController::GetDeviceCommunicationParameters() {
	std::string finalStr = "";
	enum com_ErrorCodes comErrno = (com_ErrorCodes)-1;
	char deviceDataStr[100];
	int result;

	memset(deviceDataStr, 0, sizeof(deviceDataStr));

	// Check that the SIM is present
	int simPresent = -1;
	comErrno = (com_ErrorCodes)-1;
	result = com_GetDevicePropertyInt(COM_PROP_GSM_SIM_PRESENT, &simPresent, &comErrno);
	DBGF_TRACE("sim = [%d], return = [%d], commerr = [%d]", simPresent, result, comErrno);
	if (simPresent != 1) {
		finalStr =  tr(UI_STR_NO_SIM_PRESENT);
		return finalStr;
	}

	// Get the name of the network provider
	std::string mobileCode;
	memset(deviceDataStr, 0, sizeof(deviceDataStr));
	comErrno = (com_ErrorCodes)-1;
	result = com_GetDevicePropertyString(COM_PROP_GSM_HOME_OPERATOR, deviceDataStr, sizeof(deviceDataStr), &comErrno);
	DBGF_TRACE("Network name = [%s], return = [%d], commerr = [%d]", deviceDataStr, result, comErrno);
	if (result != 0) {
		// If failed to get the Home operator then fetch the MCC-MNC
		memset(deviceDataStr, 0, sizeof(deviceDataStr));
		comErrno = (com_ErrorCodes)-1;
		result = com_GetDevicePropertyString(COM_PROP_GSM_HOME_MCC, deviceDataStr, sizeof(deviceDataStr), &comErrno);
		DBGF_TRACE("MCC = [%s], return = [%d], commerr = [%d]", deviceDataStr, result, comErrno);
		if (comErrno != COM_ERR_NONE) {
			return tr(UI_STR_NOT_AVAILABLE);
		}

		mobileCode = deviceDataStr;

		memset(deviceDataStr, 0, sizeof(deviceDataStr));
		comErrno = (com_ErrorCodes)-1;
		result = com_GetDevicePropertyString(COM_PROP_GSM_HOME_MNC, deviceDataStr, sizeof(deviceDataStr), &comErrno);
		DBGF_TRACE("MNC = [%s], return = [%d], commerr = [%d]", deviceDataStr, result, comErrno);
		mobileCode += "-";
		mobileCode += deviceDataStr;
		mobileCode += " (MCC-MNC)";
	}
	else {
		mobileCode = deviceDataStr;
	}

	finalStr += mobileCode;

	memset(deviceDataStr, 0, sizeof(deviceDataStr));
	comErrno = (com_ErrorCodes)-1;
	result = com_GetDevicePropertyString(COM_PROP_GSM_IMSI, deviceDataStr, sizeof(deviceDataStr), &comErrno);
	DBGF_TRACE("imsi = [%s], return = [%d], commerr = [%d]", deviceDataStr, result, comErrno);
	finalStr +=  "\n";
	finalStr += deviceDataStr;

	// Get the RAT 3G/2G
	int rat = -1;
	std::string ratType = "";
	comErrno = (com_ErrorCodes)-1;
	result = com_GetDevicePropertyInt(COM_PROP_RADIO_ACCESS_TECH, &rat, &comErrno);
	DBGF_TRACE("rat = [%d], return = [%d], commerr = [%d]", rat, result, comErrno);
	finalStr +=  " ";
	if (COM_GPRS_ACT_2G == rat) {
		ratType = "2G";
	}
	else if (COM_GPRS_ACT_3G == rat) {
		ratType = "3G";
	}
	finalStr += ("\n" + ratType);

	// Get the Frequency
	int freq = -1;
	comErrno = (com_ErrorCodes)-1;
	result = com_GetDevicePropertyInt(COM_PROP_GSM_FREQ, &freq, &comErrno);
	DBGF_TRACE("freq = [%d], return = [%d], commerr = [%d]", freq, result, comErrno);
	finalStr +=  " ";
	finalStr += utility::inttostr(freq) + " MHz";

	// Get the RSSI strength
	int rssi = -1;
	comErrno = (com_ErrorCodes)-1;
	result = com_GetDevicePropertyInt(COM_PROP_GSM_SIGNAL_RSSI, &rssi, &comErrno);
	DBGF_TRACE("rssi = [%d], return = [%d], commerr = [%d]", rssi, result, comErrno);
	finalStr +=  " ";
	finalStr += utility::inttostr(rssi) + " RSSI";

	return finalStr;
}

std::string OutOfBoxViewController::GetBatteryParameters() {
	std::string finalStr = "";
	char batteryDataStr[100];
	int result;

	std::string serialno = "";
	result = vfisysinfo::sysGetPropertyString(vfisysinfo::SYS_PROP_BATTERY_SERIALNO, serialno);
	DBGF_TRACE("return = [%d], serialno = [%s]", result, serialno.c_str());
	finalStr = serialno;

	int fullCharge = 0;
	result = vfisysinfo::sysGetPropertyInt(vfisysinfo::SYS_PROP_BATTERY_CAPACITY, &fullCharge);
	DBGF_TRACE("return = [%d], fullCharge = [%d]", result, fullCharge);
	finalStr += " Full charge " + utility::inttostr(fullCharge) + " mAh";

	int chargelevel = 0;
	result = vfisysinfo::sysGetPropertyInt(vfisysinfo::SYS_PROP_BATTERY_CHARGE_LEVEL, &chargelevel);
	DBGF_TRACE("return = [%d], chargelevel = [%d]", result, chargelevel);
	finalStr += " Remaining " + utility::inttostr(chargelevel) + "%";

	int voltage = 0;
	result = vfisysinfo::sysGetPropertyInt(vfisysinfo::SYS_PROP_BATTERY_VOLTAGE, &voltage);
	DBGF_TRACE("return = [%d], voltage = [%d]", result, voltage);
	finalStr += " Voltage " + utility::inttostr(voltage) + " mV";

	return finalStr;
}

bool OutOfBoxViewController::ResetTerminal() {
	//reset config
	bool ret = AppComponents::getInstance()->getConfig()->reset();

	std::string strLibINI;

#ifdef _VRXEVO
	strLibINI = "afclibconfig.ini";	
#else
	strLibINI = "flash/afclibconfig.ini";
#endif

	DBGF_TRACE("Deleteing %s", strLibINI.c_str());
	remove(strLibINI.c_str());

	return ret;
}
