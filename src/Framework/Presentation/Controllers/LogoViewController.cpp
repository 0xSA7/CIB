/*
 * LogoViewController.cpp
 *
 *  Created on: Apr 8, 2014
 *      Author: gssdev
 */

#ifdef _VRXEVO
#include <svc_net.h>
#endif

#include "LogoViewController.h"
#include <stdlib.h>
#include <log/liblog.h>
#include <html/gui.h>
#include <html/gui_error.h>
#include "Framework\Presentation\Views\InputView.h"
#include "Framework\AppComponents\AppComponents.h"
#include "Framework\Core\Utilities\string_utils.h"
#include "Framework\AppComponents\Config\keys_config.h"
#include "AboutViewController.h"
#include "AlertYesNoViewController.h"


#include "Framework\Presentation\UI\UIDefines.h"
#include "Framework\Presentation\UI\Translation.h"
#include "OutOfBoxViewController.h"
#include "FlatMenuVC.h"
#include "CommsSettingsViewController.h"
#include "Framework\Core\Shared\Common.h"
#include "Framework\Presentation\Views\LogoView.h"

using namespace LogoVC;

const int LogoViewController::SETTINGS = 2;
const int LogoViewController::TRANSACTION = 3;
const int LogoViewController::OK = 4;
const int LogoViewController::CLEAR = 5;
const int LogoViewController::CANCEL = 6;
const int LogoViewController::MENU = 7;
const int LogoViewController::CONFIGURATION = 8;
const int LogoViewController::WORKINGKEY = 9;
const int LogoViewController::SELECTAPP = 10;
const int LogoViewController::QR = 11;
const int LogoViewController::QR_MENU = 12;
const int LogoViewController::CURRENT_IP = 13;
LogoViewController::LogoViewController() :
    BViewController(view_controller::vcIDIdle) {
//	mConfigProvider = AppComponents::getInstance()->getConfig();
}

LogoViewController::~LogoViewController() {
	;
}

void LogoViewController::init() {
	presentation::LogoView *view = new presentation::LogoView(LogoViewId);
	view->setTitle("Purchase");
    view->setHeader("Amount");
    view->setMessage("Enter to continue");

    view->setHtmlVariables(transtypeBttnId, TRANSACTION);
    view->setPositiveButtonCaption(tr(UI_STR_BUTTON_OK)/* "OK"*/);
    view->setPositiveButtonRetcode(OK);
    view->setMenuButtonRetcode(MENU);
    view->setConfigurationButtonRetcode(CONFIGURATION);
    view->setQRButtonRetcode(QR);
    view->setSelectAPPButtonRetcode(SELECTAPP);
    view->setWorkingButtonRetcode(WORKINGKEY);
    view->setQrMenuButtonRetcode(QR_MENU);
    view->setCurrentIPButtonRetcode(CURRENT_IP);
    view->setMenuButtonCaption(tr(UI_STR_BUTTON_MENU)/* "OK"*/);
    view->setNegativeButtonCaption(tr(UI_STR_BUTTON_CANCEL)/*"CANCEL"*/);
    view->setCancelButtonRetcode(CANCEL);
       // Magic numbers!
    view->setInputDataType(presentation::IDLE_AMOUNT);
    int currencyExponent = 2;
//    mConfigProvider->get(config::CONFIG_TERMINAL_CURRENCY_DECIMALS, currencyExponent);
    AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_CURRENCY_DECIMALS, currencyExponent);

	view->setInputPrecision(currencyExponent);
    view->setMaxSize(8);
    view->setInputSize(8);


    //std::string val ="";
	//int timeout=3000;
	//mConfigProvider->get(std::string(config::CONFIG_TERMINAL_IDLE_TIMEOUT), val);
	//if(val != "")
		//timeout = std::stoi(val)*1000;

	std::string cashierOn = "";
    AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_CASHIERON, cashierOn);
    	if (cashierOn == "1") {
    		view->SetTimeoutInMillisecs(2000);//for auto settlement
    	}else{
    		view->SetTimeoutInMillisecs(30000);//for auto settlement
    	}


    std::string lData;
    lData.clear();
//       mConfigProvider->get(std::string(config::CONFIG_ACQUIRER_DISPNAME), lData);
    AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_ACQUIRER_DISPNAME), lData);
  
	if(!lData.empty()){
   		view->setAppName(lData);
   		}
    addView(view->getID(), view) ;
    setActiveViewByName(view->getID());

    //--EMAD--131220--
       std::string upgOn ="";
     	AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_UPGON, upgOn);
     		if(upgOn == "1")
     		{

   		    view->setQrMenuButtonName("QR Menu");
     		}
     		else
     		{
     			view->setQrMenuButtonName("");
     		}



}

unsigned long long LogoViewController::getAmount() {
	unsigned long long amount;
	presentation::LogoView *view = dynamic_cast<presentation::LogoView *>(getActiveView());
	std::string amtStr = view->getDataStr();
	utility::strtoull(amtStr.c_str(), &amount, 10);
	return amount;
}

int LogoViewController::handleUIEvent(int viewRetunValue) {
    DBGF_TRACE("Idle handleUIEvent: viewRetunValue %d", viewRetunValue);
    presentation::LogoView *view = dynamic_cast<presentation::LogoView *>(getActiveView());


	 //Some UI event happened, stop screen saver timer (except for UI_ERR_WAIT_TIMEOUT, which
	 //is handled above separately above)

    if(viewRetunValue != VC_EVT_RET_WAIT_TIMEOUT) {
		DBGF_TRACE("Stop the screensaver timer");
		// stopScreenSaverTimer();

    }

	 //NOTE: DO NOT return in the middle. We're doing resetScreenSaverTimer at the end. If you need
	 //to return before that, please make sure that you reset the screen saver timer before leaving.

	switch (viewRetunValue) {
        case VC_EVT_RET_WAIT_TIMEOUT: {
			DBGF_TRACE("IdleVC::handleEvent getting return code is timed out. Probably there is no return code at all. Work around: skip this event (do nothing)");
			// Clear the  date from the view display when one cycle of transaction
			// is complete
			if (view)
				view->clearData();

			return ContinueExecution;
		}

        case OK: {
        	DBGF_TRACE("IdleViewController::handleUIEvent: Implement Purchase");

        	scheduleRefreshView();
        }
        break;

        case CLEAR: {

            scheduleRefreshView();
        }
        break;

        case SETTINGS: {

        	DBGF_TRACE("handleUIEvent: Settings button clicked");
            scheduleRefreshView();
        }
        break;

        case TRANSACTION: {
        	DBGF_TRACE("handleUIEvent: Do TransactionType");
        	// doFlatMenu();
        	generic::FlatMenuVC vc;
        	vc.execute();
        	if (vc.getReturnType() == VC_EVT_RET_VALUE) {
        		common::TransactionType type = vc.getTransactionType();
        		DBGF_TRACE("transaction type selected %d", type);
        		switch(type) {
        			case common::ABOUT: {
        				DBGF_TRACE("handleUIEvent: Settings button clicked");
        				AboutViewController aboutVC;
        				aboutVC.execute();
        				scheduleRefreshView();
        			}
        			break;

        			case common::RESET_TERMINAL: {

        				generic::AlertYesNoViewController vc;
						vc.setTitle("Reset Terminal");
						vc.setHeader("Reset Terminal");
						vc.setMessage("All the Terminal info will be deleted. Do you wish to continue?");
						vc.execute();

						if(vc.getReturnType() == VC_EVT_RET_YES) {

							OutOfBoxViewController oob;
							oob.init();
							oob.ResetTerminal();
							oob.execute();
						}

						else if(vc.getReturnType() == VC_EVT_RET_NO){
							scheduleRefreshView();
						}
        			}
        			break;

        			case common::COMMS_SETTINGS: {
        				CommsSettingsViewController commsVC;
        				commsVC.init();
        				commsVC.execute();
        				scheduleRefreshView();
        			}
        			break;
        			default: {
        				DBGF_TRACE("Unexpected return type %s", type);
        				scheduleRefreshView();
        			}

        		}
        	}

            scheduleRefreshView();
        }
        break;
		
        default: {
            DBGF_TRACE("Unexpected return code %d", viewRetunValue);

            scheduleRefreshView();
        }
	} // switch

	// Clear the  date from the view display when one cycle of transaction
	// is complete
	if (view) {
		DBGF_TRACE("Calling ClearData function");
	    view->clearData();

	}
	std::string lData;
	lData.clear();

	config::IConfigProvider* mConfigProvider=AppComponents::getInstance()->getConfig();
//	mConfigProvider->get(std::string(config::CONFIG_ACQUIRER_APP_NAME), lData);
	AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_ACQUIRER_APP_NAME), lData);

	if(!lData.empty()){
		view->setAppName(lData);
		}

	//--EMAD--131220--
	       std::string upgOn ="";
	     	AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_UPGON, upgOn);
	     		if(upgOn == "1")
	     		{

	   		    view->setQrMenuButtonName("QR Menu");
	     		}
	     		else
	     		{
	     			view->setQrMenuButtonName("");
	     		}


    // Re-enable screen saver timer
    DBGF_TRACE("Reset the screensaver timer");
	// resetScreenSaverTimer();
	return ContinueExecution ;
}
