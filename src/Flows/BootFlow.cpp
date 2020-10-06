/*
 * BootFlow.cpp
 *
 *  Created on: Feb 12, 2015
 *      Author: John K Gummadi
 */

#include "BootFlow.h"
#include "RefPayAppApp.h"

#include <log/liblog.h>
#include <html/gui.h>

#include "Framework\Presentation\Controllers\StatusVC.h"
#include "Framework\Presentation\Controllers\OutOfBoxViewController.h"
#include "Framework\AppComponents\AppComponents.h"
#include "Config\configkeys.h"

#include "Framework\AppComponents\FinancialTransactions\Logon.h"
#include "Framework\Presentation\Controllers\AlertMessageViewController.h"
#include "Framework\AppComponents\Config\ConfigINI\ConfigINI.h"
#include "Framework\AppComponents\Config\NetworkProfile.h"
//#include "Framework\AppComponents\Acquirer\SPSAcquirer\SPSAcquirerError.h"
#include "Framework\AppComponents\Acquirer\ProtocolError.h"

namespace RefPayApp {

BootFlow::BootFlow() : BaseFlow() {
	mDisplayOOB = false;
	params.type = common::BOOT;
	params.name = "RefPayApp";
}

BootFlow::~BootFlow() {
	// TODO Auto-generated destructor stub
}

FlowReturn BootFlow::execute() {
	vfigui::uiSetPropertyInt(vfigui::UI_PROP_TIMEOUT, -1);
	DBGF_TRACE("Showing Splash Screen");

	vfiafc::Application *app = getApplication();
	//generic::StatusVC::displaySplashScreen("Starting application...", 40);
	app->initADK();

	//20-09-2020 AELSHAL init Apps after getting comms up
	app->initApps();
/*
	if (getDisplayOOB()) {

		readCommSettings();

		if(mOOBEnabled) {
			ConfigureOOB();
		}
	}
*/
    return FLOW_RET_OK;
}

bool BootFlow::LogonCurrentMerchant()
{
//    vfiafc::TransactionParams params;
//    vfiafc::Logon logon(params);
//    int extendedError = 0;
//    bool result = logon.execute(extendedError);
//    if (!result)
//    {
//        DBGF_ERROR("Logon failed, error = %d", extendedError);
//        if (extendedError == SPS_KI_MISSING_ERROR)
//        {
//            generic::AlertMessageViewController::displayError("Logon", "Key Injection is missing");
//        }
//        else if (extendedError == HOST_COMM_CONNECT_ERROR)
//        {
//            generic::AlertMessageViewController::displayError("Logon", "Cannot establish connection");
//        }
//        else
//        {
//            generic::AlertMessageViewController::displayError("Logon", "Failed");
//        }
//    }

	return true;
}


void BootFlow::ConfigureOOB() {
	OutOfBoxViewController oob;
	oob.init();
	oob.execute();
}


void BootFlow::readCommSettings() {
	NetworkProfile *networkProfile = AppComponents::getInstance()->getNetworkProfile();

	ConfigINI iniFile("appconfig.ini");

	mOOBEnabled = true;
	iniFile.get("OutOfBoxRequired", mOOBEnabled);

	std::string strDefConnection = MEDIA_ETHERNET;

	std::map<std::string, std::string> mapDevConnTypes;

	if(iniFile.SelectSection("DefaultConnectionTypes")) {

		iniFile.GetStringParams(mapDevConnTypes);
		std::string strDevice = networkProfile->GetDeviceName();

		std::map<std::string, std::string>::iterator it = mapDevConnTypes.find(strDevice);
		if(it != mapDevConnTypes.end()) 
			strDefConnection = it->second;
	}

	if(strDefConnection == "DHCP") {
		if(iniFile.SelectSection("DHCP")) {

			networkProfile->SetCurrentMedia("ETH");

			std::string strHostURL;
			iniFile.get("HostURL", strHostURL);
			networkProfile->SetHostURL(strHostURL.c_str());

			int nPort;
			iniFile.get("Port", nPort);
			networkProfile->SetHostPort(nPort);

			bool SSLEnabled = false;
			iniFile.get("SSLEnabled", SSLEnabled);
			networkProfile->SetSSLEnabled(SSLEnabled);

			int nNII;
			iniFile.get("NII", nNII);

			networkProfile->SetNII(nNII);

			networkProfile->SetDHCPEnabled("1");
		}
	}
	else if(strDefConnection == "GPRS") {

		if(iniFile.SelectSection("GPRS")) {		

			networkProfile->SetCurrentMedia("GPRS");

			std::string strIP;
			iniFile.get("IPAddress", strIP);
			networkProfile->SetHostURL(strIP.c_str());

			int nPort;
			iniFile.get("Port", nPort);
			networkProfile->SetHostPort(nPort);

			std::string strAPN;
			iniFile.get("APN", strAPN);
			networkProfile->SetAPN(strAPN.c_str());

			bool SSLEnabled = false;
			iniFile.get("SSLEnabled", SSLEnabled);
			networkProfile->SetSSLEnabled(SSLEnabled);

			std::string strPhone;
			iniFile.get("PhoneNumber", strPhone);
			networkProfile->SetPhoneNumber(strPhone.c_str());

			int nNII;
			iniFile.get("NII", nNII);
			networkProfile->SetNII(nNII);

			std::string strUserName;
			iniFile.get("UserName", strUserName);
			networkProfile->SetUserName(strUserName.c_str());

			std::string strPassword;
			iniFile.get("Password", strPassword);
			networkProfile->SetPassword(strPassword.c_str());
		}

	}
	else if(strDefConnection == "ETH") {

				if(iniFile.SelectSection("ETH")) {

					networkProfile->SetCurrentMedia("ETH");

					std::string strIP;
					iniFile.get("HostURL", strIP);
					networkProfile->SetHostURL(strIP.c_str());

					int nPort;
					iniFile.get("Port", nPort);
					networkProfile->SetHostPort(nPort);


					//Terminal
					std::string IPAddress;
					iniFile.get("IPAddress", IPAddress);
					networkProfile->SetTerminalIP(IPAddress.c_str(),MEDIA_ETHERNET);

					std::string GATEWAY;
					iniFile.get("GATEWAY", GATEWAY);
					networkProfile->SetGatewayIP(GATEWAY.c_str(),MEDIA_ETHERNET);

					std::string NETMASK;
					iniFile.get("NETMASK", NETMASK);
					networkProfile->SetSubmnetMask(NETMASK.c_str(),MEDIA_ETHERNET);

					std::string DNS_1;
					iniFile.get("DNS_1", DNS_1);
					networkProfile->SetPrimaryDNS(DNS_1.c_str(),MEDIA_ETHERNET);

					std::string DNS_2;
					iniFile.get("DNS_2", DNS_2);
					networkProfile->SetSecondaryDNS(DNS_1.c_str(),MEDIA_ETHERNET);
					//
					int nNII;
					iniFile.get("NII", nNII);
					networkProfile->SetNII(nNII);
				  }

				}


	networkProfile->ApplyCurrentProfile();
}


} /* namespace RefPayApp */
