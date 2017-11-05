
#include <log/liblog.h>
#include <sstream>
#include <set>

#include "WifiConfigViewController.h"
#include "Framework\AppComponents\AppComponents.h"
#include "Framework\Presentation\Views\ButtonListView.h"
#include "AlertMessageViewController.h"
#include "AlertYesNoViewController.h"
#include <algorithm>
#include "Framework\Presentation\Views\ScrollListView.h"
#include "Framework\Presentation\Views\TextInputView.h"

enum WifiViewMenuIDs
{
	ADD_NETWORK = VC_EVT_RET_MAX_AFC_VALUE + 1,
	REFRESH = VC_EVT_RET_MAX_AFC_VALUE + 2
};

WifiConfigViewController::WifiConfigViewController() :
            BViewController(view_controller::vcIDWifiConfig),
			SSIDViewId("SSIDViewId"), SecTypeViewId("SecTypeViewId"),
			AuthAlgoViewId("AuthAlgoViewId"), SecKeyViewId("SecKeyViewId"),
			NetworksViewId("NetworksViewId")
{
}

WifiConfigViewController::~WifiConfigViewController()
{

}

void WifiConfigViewController::init()
{
	initNetworks();
	initSSID();
	initSecType();
	initAuthAlgo();
	initSecKey();

	setActiveViewByName(NetworksViewId);

}

void WifiConfigViewController::initNetworks()
{
	//presentation::ButtonListView *listView = new presentation::ButtonListView(NetworksViewId);
	vdefc::ScrollListView *listView = new vdefc::ScrollListView(NetworksViewId);
	networks_view_ = dynamic_cast<BaseView *>(listView);
	listView->SetTimeoutInMillisecs(-1);

	addView(listView);

	listView->setTitle("Wi-Fi");
	listView->setHeader("Select Network");
	listView->setCancelRetcode(VC_EVT_RET_CANCEL);

	listView->setHtmlVariables(generic::ButtonsViewNS::nextPageButtonRetcodeId, VC_EVT_RET_NEXT_PAGE_BUTTON);
	listView->setHtmlVariables(generic::ButtonsViewNS::prevPageButtonRetcodeId, VC_EVT_RET_PREV_PAGE_BUTTON);


}

void WifiConfigViewController::displayProgress(const char *message)
{
	scanning_msg_.setStyle(generic::WAIT_STYLE);
	scanning_msg_.setTitle("Setup");
	scanning_msg_.setHeader("Wi-Fi");
	scanning_msg_.setMessage(message);
	scanning_msg_.executeAsMessage();
}

void WifiConfigViewController::preExecute()
{
	RefreshNetworks();
}

void WifiConfigViewController::RefreshNetworks()
{
	for(std::map<int, wlan::Profile *>::iterator itr = map_wlan_networks_.begin(); itr != map_wlan_networks_.end(); itr++)
	{
		wlan::Profile *net = (wlan::Profile *)itr->second;
		if(net)
			delete net;
	}

	map_wlan_networks_.clear();

	vdefc::ScrollListView *listView = dynamic_cast<vdefc::ScrollListView *>(getActiveView());

	listView->cleanButtonsList();

	//////////////////////////////////////////////////////////////////////////
	displayProgress("Scanning...");

	DBGF_TRACE("");
	DBGF_TRACE("===============Networks===============");

	std::set<std::string> setSSIDs;

	std::vector<wlan::Profile *> vecNetworks = wlan::getSiteSurvey();
	int index = 0;
	for(std::vector<wlan::Profile *>::iterator itr = vecNetworks.begin(); itr != vecNetworks.end(); itr++, index++)
	{
		wlan::Profile *net = (wlan::Profile *)(*itr);
		std::string ssid = net->getSsid();

		DBGF_TRACE("[%s]. Sec %d, AuthAlg %d, RSSI %d", ssid.c_str(), (int)net->getSecurity(), wlan::OPEN, //(int)net->getAuthAlg(),
			net->getRssi());

		std::set<std::string>::iterator itrSSID = setSSIDs.find(ssid);
		if(itrSSID == setSSIDs.end())
		{
			generic::Button btnNetwork(ssid, index);
			listView->addButton(btnNetwork);

			map_wlan_networks_[index] = net;

			setSSIDs.insert(ssid);
		}

	}

	DBGF_TRACE("===============Networks===============");
	DBGF_TRACE("");

	generic::Button btnOpen("Add Network", ADD_NETWORK);
	listView->addButton(btnOpen);
	generic::Button btnShared("Refresh", REFRESH);
	listView->addButton(btnShared);
}

void WifiConfigViewController::initSSID()
{
	presentation::TextInputView *text_view = new presentation::TextInputView(SSIDViewId);
	ssid_view_ = dynamic_cast<BaseView *>(text_view);
	addView(ssid_view_);

	text_view->setTitle("Wi-Fi");
	text_view->setMessage("Network name (SSID)");

	text_view->setPositiveButtonRetcode(VC_EVT_RET_VALUE);
	text_view->setNegativeButtonRetcode(VC_EVT_RET_CANCEL);
	text_view->setCancelButtonRetcode(VC_EVT_RET_CANCEL);


//	addNavigation(SSIDViewId, SSID_ENTERED, SSIDViewId);
}

void WifiConfigViewController::initSecKey()
{
	presentation::TextInputView *text_view = new presentation::TextInputView(SecKeyViewId);
	sec_key_view_ = dynamic_cast<BaseView *>(text_view);
	addView(text_view);

	text_view->setTitle("Wi-Fi");
	text_view->setMessage("Security Key");

	text_view->setPositiveButtonRetcode(VC_EVT_RET_VALUE);
	text_view->setNegativeButtonRetcode(VC_EVT_RET_CANCEL);
	text_view->setCancelButtonRetcode(VC_EVT_RET_CANCEL);

//	addNavigation(SSIDViewId, SSID_ENTERED, SSIDViewId);
}


void WifiConfigViewController::initAuthAlgo()
{
	presentation::ButtonListView *listView = new presentation::ButtonListView(AuthAlgoViewId);
	auth_algo_view_ = dynamic_cast<BaseView *>(listView);
	listView->SetTimeoutInMillisecs(-1);

	addView(listView);

	listView->setTitle("Wi-Fi");
	listView->setHeader("Authentication Algorithm");
	listView->setCancelRetcode(VC_EVT_RET_CANCEL);

	generic::Button btnOpen("Open", wlan::OPEN);
	listView->addButton(btnOpen);
	generic::Button btnShared("Shared", wlan::SHARED);
	listView->addButton(btnShared);
}

void WifiConfigViewController::initSecType()
{
	presentation::ButtonListView *listView = new presentation::ButtonListView(SecTypeViewId);
	sec_type_view_ = dynamic_cast<BaseView *>(listView);
	listView->SetTimeoutInMillisecs(-1);

	addView(listView);

	listView->setTitle("Wi-Fi");
	listView->setHeader("Select Security Type");
	listView->setCancelRetcode(VC_EVT_RET_CANCEL);

	generic::Button btnNone("Open", wlan::NONE);
	listView->addButton(btnNone);
	generic::Button btnWEP("WEP", wlan::WEP);
	listView->addButton(btnWEP);
	generic::Button btnWPAPSK("WPA-PSK", wlan::WPA_PSK);
	listView->addButton(btnWPAPSK);
	generic::Button btnWPA2PSKn("WPA2-PSK", wlan::WPA2_PSK);
	listView->addButton(btnWPA2PSKn);

//	addNavigation(SecTypeViewId, SEC_TYPE_ENTERED, SSIDViewId);

}

int WifiConfigViewController::handleUIEvent(int retcode)
{
	DBGF_TRACE("WifiConfigViewController %d", retcode);

	if(retcode == VC_EVT_RET_CANCEL)
	{
		setReturnType(VC_EVT_RET_CANCEL);
		return TerminateExecution;
	}

	bool save_and_exit = false;

	BaseView *activeView = getActiveView();

	DBGF_TRACE("ActiveView %x", (int)activeView);

	if(activeView == networks_view_)
	{
		if(retcode >= 0 && retcode < VC_EVT_RET_VALUE)
		{
			std::map<int, wlan::Profile *>::iterator itr = map_wlan_networks_.find(retcode);
			if(itr != map_wlan_networks_.end())
			{
				wlan::Profile *net = itr->second;

				wlan_profile_.setSsid(net->getSsid());
				DBGF_TRACE("Setting: SSID [%s], Sec %d", net->getSsid().c_str(), net->getSecurity());
				wlan_profile_.setSecurity(net->getSecurity());
				//wlan_profile_.setAuthAlg(net->getAuthAlg());
				wlan_profile_.setAuthAlg(wlan::OPEN);
				//wlan_profile_.setRssi(net->getRssi());

				sec_type_ = net->getSecurity();
				ssid_ = net->getSsid();

				if(sec_type_ == wlan::WEP)
				{
					generic::AlertMessageViewController::displayError("Wi-Fi", "WEP networks are not supported. Please select another network");

					setActiveViewByName(NetworksViewId);
				}
				else if(sec_type_ == wlan::OPEN)
				{
					save_and_exit = true;
				}
				else
				{
					setActiveViewByName(SecKeyViewId);
				}

			}
			else
			{
				DBGF_TRACE("Network not found %d", retcode);
				setActiveViewByName(NetworksViewId);
			}
		}
		else 
		{
			if(retcode == ADD_NETWORK)
			{
				DBGF_TRACE("add network entered");
				setActiveViewByName(SSIDViewId);
			}
			else if(retcode == REFRESH)
			{
				DBGF_TRACE("Refreshing...");

				RefreshNetworks();
				setActiveViewByName(NetworksViewId);
			}
			else if(retcode == VC_EVT_RET_NEXT_PAGE_BUTTON)
			{
				DBGF_TRACE("VC_EVT_RET_NEXT_PAGE_BUTTON");
				vdefc::ScrollListView *view = dynamic_cast<vdefc::ScrollListView *>(getActiveView());
				view->switchToNextPage();

				
			}
			else if(retcode == VC_EVT_RET_PREV_PAGE_BUTTON)
			{
				DBGF_TRACE("VC_EVT_RET_PREV_PAGE_BUTTON");
				vdefc::ScrollListView *view = dynamic_cast<vdefc::ScrollListView *>(getActiveView());
				view->switchToPrevPage();

			}

		}

	}//if ssid_view_

	else if(activeView == ssid_view_)
	{
		switch (retcode)
		{
		case VC_EVT_RET_VALUE:
		{
			DBGF_TRACE("VC_EVT_RET_VALUE entered", retcode);

			std::string ssid;
			presentation::TextInputView *view = dynamic_cast<presentation::TextInputView *>(getActiveView());
			if(view)
			{
				ssid = view->getDataStr();
			}
				
			if(!ssid.empty())
			{
				DBGF_TRACE("SSID entered [%s]", ssid.c_str());
				ssid_ = ssid;

				wlan_profile_.setSsid(ssid);

				setActiveViewByName(SecTypeViewId);
			}
			else
			{
				generic::AlertMessageViewController::displayError("Wi-Fi", "Please specify a network name");
			}

		}
		break;
		default:
		{
			DBGF_TRACE("handleUIEvent unexpected retcode. refreshing...");
		}
		break;
		}//switch (retcode)

	}//if ssid_view_

	else if(activeView == sec_type_view_)
	{
		switch(retcode)
		{
		case wlan::NONE:
		{
			wlan_profile_.setSecurity(wlan::NONE);
		}
		break;
		case wlan::WEP:
		{
			setActiveViewByName(AuthAlgoViewId);

			wlan_profile_.setSecurity(wlan::WEP);

		}
		break;
		case wlan::WPA_PSK:
		case wlan::WPA2_PSK:
		{
			wlan_profile_.setSecurity((wlan::SecurityType)retcode);

			setActiveViewByName(AuthAlgoViewId);
		}
		break;
		default:
		{
			DBGF_TRACE("Unknown security type %d", retcode);
		}
		break;

		}
		sec_type_ = (wlan::SecurityType)retcode;

		DBGF_TRACE("Selected sec type %d", retcode);
		if(sec_type_ == wlan::NONE)
			save_and_exit = true;

	}//if sec_type_view_

	else if(activeView == auth_algo_view_)
	{
		setActiveViewByName(SecKeyViewId);
		DBGF_TRACE("Setting Auth algo %d", retcode);

		wlan_profile_.setAuthAlg((wlan::AuthAlg)retcode);

	}//if auth_algo_view_

	else if(activeView == sec_key_view_)
	{
		std::string sec_key;
		presentation::TextInputView *view = dynamic_cast<presentation::TextInputView *>(activeView);
		if(view)
		{
			sec_key = view->getDataStr();
		}

		if(!sec_key.empty())
		{
			sec_key_ = sec_key;

			if(sec_type_ == wlan::WPA_PSK || sec_type_ == wlan::WPA2_PSK)
			{
				wlan_profile_.setPsk(sec_key_);
			}
			else if(sec_type_ == wlan::WEP)
			{
				//not supported yet
				wlan_profile_.setWep0(sec_key_);
			}

			DBGF_TRACE("Sec key [%s]", sec_key.c_str());
			save_and_exit = true;
		}
		else
		{
			generic::AlertMessageViewController::displayError("Wi-Fi", "Please specify a security key");
			setActiveViewByName(SecKeyViewId);
		}

	}//if sec_key_view_
	else
	{
		DBGF_TRACE("Unknown view...");

	}

	if(save_and_exit)
	{
		wlan_profile_.save();

		AppComponents::getInstance()->getNetworkProfile()->SetExternalProfileName("NET_PROFILE");

		displayProgress("Checking connection...");

		bool success = AppComponents::getInstance()->getNetworkProfile()->CheckConnection();
		if(!success)
		{
			if(DisplayErrorAndTryAgain())
			{
				setActiveViewByName(NetworksViewId);
				scheduleRefreshView();
				return ContinueExecution;
			}
			else
			{
				setReturnType(VC_EVT_RET_VALUE);
				return TerminateExecution;
			}
		}
		else
		{
			generic::AlertMessageViewController::displayNotification("Setup", "Connection Successful");
			setReturnType(VC_EVT_RET_VALUE);
			return TerminateExecution;
		}
	}
	else
	{
		scheduleRefreshView();
		return ContinueExecution;
	}
}

bool WifiConfigViewController::DisplayErrorAndTryAgain()
{
	generic::AlertYesNoViewController vc;
	vc.setTitle("Setup");
	vc.setHeader("Wi-Fi");
	vc.setMessage("Failed to connect to the selected network. Do you want to change setting ?");
	vc.execute();

	if(vc.getReturnType() == VC_EVT_RET_YES)
	{
		return true;
	}

	return false;
}


