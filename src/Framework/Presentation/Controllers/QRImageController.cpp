/*
 * QRImageController.cpp
 *
 *  Created on: Sep 13, 2019
 *      Author: Lenovo
 */

#include "QRImageController.h"

#include "Framework\Presentation\UI\Translation.h"
#include "Framework\Presentation\UI\UIDefines.h"

#include <log/liblog.h>

#include "Framework\Core\Events\BaseEvents.h"


#include "Framework\AppComponents\Config\keys_config.h"
#include "Framework\AppComponents\AppComponents.h"
namespace generic {

QRImageController::QRImageController(std::string aQRISO,std::string aTitle) :
    	    	    BViewController(view_controller::vcIDAlert){

    init(aQRISO,aTitle);
}

QRImageController::~QRImageController() {

}
void QRImageController::init(std::string aQRISO,std::string aTitle){


    timeoutSec = -1;//getIdleTerminalTimeout();
    pressedButton = M_UNDEFINED_ALERT_BUTTON;
    view = new QRView(aQRISO);
    view->setCancelRetcode(VC_EVT_RET_CANCEL);
    view->setPositiveButtonRetcode(VC_EVT_RET_YES);
    view->setPositiveButtonCaption(tr(UI_STR_ENTER_BUTTON));
    view->setNegativeButtonCaption(tr(UI_STR_BUTTON_CANCEL));
    view->setNegativeButtonRetcode(VC_EVT_RET_NO);
    view->setExtraButtonRetcode(VC_EVT_RET_EXTRA_BUTTON);
    view->setTitle(aTitle);

	int timeout=120000;
	std::string val="";
	AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_TERMINAL_UPG_QR_IDLE_TIME_OUT), val);
	if(val != "")
		timeout = std::stoi(val)*1000;
	view->SetTimeoutInMillisecs(timeout);


    addView("main", view);
    setActiveViewByName("main");
}
int QRImageController::handleUIEvent(int retcode) {
	DBGF_TRACE("QRImageController:handleUIEvent = [%d]", retcode);

    int returnVal = ContinueExecution;

    switch (retcode) {
		// System values
		case vfigui::UI_ERR_WAIT_TIMEOUT:
			DBGF_TRACE("handleUIEvent skip this event (do nothing)")
			;

		    BaseEvents::getInstance()->stopTimer(mainTimeoutTimerId);
			break;
		case vfigui::UI_ERR_TIMEOUT: {
			setReturnType(VC_EVT_RET_TIMEOUT);

		    BaseEvents::getInstance()->stopTimer(mainTimeoutTimerId);
			returnVal = TerminateExecution;
			break;
		}
		case VC_EVT_RET_YES: {
				DBGF_TRACE("handleUIEvent: Positive button has been pressed");
				setReturnType(VC_EVT_RET_YES);

			    BaseEvents::getInstance()->stopTimer(mainTimeoutTimerId);
				returnVal = TerminateExecution;
			}
			break;
		case VC_EVT_RET_CANCEL:
		case VC_EVT_RET_NO: {
				DBGF_TRACE("handleUIEvent: Negative button has been pressed");
				setReturnType(VC_EVT_RET_NO);

			    BaseEvents::getInstance()->stopTimer(mainTimeoutTimerId);
				returnVal = TerminateExecution;
			}
			break;

		default: {
			DBGF_TRACE("handleUIEvent unexpected retcode [%d]. refreshing...", retcode);
			scheduleRefreshView();
			break;
		}

    }

    return returnVal;
}
int QRImageController::handleTimerEvent(long timerId)
{
    DBGF_TRACE("received a timer event. handle %ld", timerId);

    BaseEvents::getInstance()->stopTimer(mainTimeoutTimerId);
    return TerminateExecution;

    //return ContinueExecution;
}

void QRImageController::startTimers()
{
    if (timeoutSec == 0)
    {
        DBGF_TRACE("timeout is 0. no need a timer");
    }
    else
    {
        mainTimeoutTimerId = BaseEvents::getInstance()->startTimer(timeoutSec * 1000);
        DBGF_TRACE("start timeout %d. handle %ld", timeoutSec, mainTimeoutTimerId);
    }
}

void QRImageController::setTimeout(int timeoutSec)
{
    this->timeoutSec = timeoutSec;
}

void QRImageController::executeIPN(std::string amount, std::string time){
	view->setQrAmount(amount);
	view->setRemianingTime(time);
	execute();
}

} /* namespace generic */
