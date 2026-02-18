/*
 * IdleViewController.cpp
 *
 *  Created on: Apr 8, 2014
 *      Author: gssdev
 */

#ifdef _VRXEVO
#include <svc_net.h>
#endif

#include "IdleViewController.h"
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

#include "OutOfBoxViewController.h"
#include "FlatMenuVC.h"
#include "CommsSettingsViewController.h"
#include "Framework\Core\Shared\Common.h"
#include "Framework\Presentation\Views\IdleView.h"

using namespace idleVC;

const int IdleViewController::SETTINGS = 2;
const int IdleViewController::TRANSACTION = 3;
const int IdleViewController::OK = 4;
const int IdleViewController::CLEAR = 5;
const int IdleViewController::CANCEL = 6;

IdleViewController::IdleViewController() :
    BViewController(view_controller::vcIDIdle) {
//	mConfigProvider = AppComponents::getInstance()->getConfig();
}

IdleViewController::~IdleViewController() {
	;
}

void IdleViewController::init(common::TransactionType Type) {
	presentation::IdleView *view = new presentation::IdleView(IdleViewId);
	this->trxType = Type;
	view->setTitle("Purchase");
    view->setHeader("Amount");
    view->setMessage("Enter to continue");

    view->setHtmlVariables(transtypeBttnId, TRANSACTION);
    view->setPositiveButtonCaption(/*tr(UI_STR_BUTTON_OK)*/ "OK");
    view->setPositiveButtonRetcode(OK);
    view->setNegativeButtonCaption(/*tr(UI_STR_BUTTON_CANCEL)*/"CANCEL");
    view->setNegativeButtonRetcode(CANCEL);

    // Magic numbers!
    view->setInputDataType(presentation::IDLE_AMOUNT);
    int currencyExponent = 2;
    AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_CURRENCY_DECIMALS, currencyExponent);
    view->setInputPrecision(currencyExponent);
    view->setMaxSize(12);
    view->setInputSize(12);
    view->SetTimeoutInMillisecs(-1);

    addView(view->getID(), view) ;
    setActiveViewByName(view->getID());

}
common::TransactionType IdleViewController::getTrxType() {
	return this->trxType;
}
unsigned long long IdleViewController::getAmount() {
	unsigned long long amount;
	presentation::IdleView *view = dynamic_cast<presentation::IdleView *>(getActiveView());
	std::string amtStr = view->getDataStr();
	utility::strtoull(amtStr.c_str(), &amount, 10);
	return amount;
}

int IdleViewController::handleUIEvent(int viewRetunValue) {
    DBGF_TRACE("Idle handleUIEvent: viewRetunValue %d", viewRetunValue);
    presentation::IdleView *view = dynamic_cast<presentation::IdleView *>(getActiveView());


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

    // Re-enable screen saver timer
    DBGF_TRACE("Reset the screensaver timer");
	// resetScreenSaverTimer();
	return ContinueExecution ;
}
