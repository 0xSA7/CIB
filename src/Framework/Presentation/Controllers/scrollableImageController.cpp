/*
 * scrollableImageController.cpp
 *
 *  Created on: Jul 24, 2018
 *      Author: Hisham Zaher
 */

#include "scrollableImageController.h"

#include "Framework\Presentation\Views\ScrollableImageView.h"

#include "Framework\Presentation\UI\Translation.h"
#include "Framework\Presentation\UI\UIDefines.h"
#include <log/liblog.h>
namespace generic {

scrollableImageController::scrollableImageController(std::string aImage,std::string aTitle):
    	    BViewController(view_controller::vcIDAlert){
	// TODO Auto-generated constructor stub
	scrollableImageController::init(aImage,aTitle);
}
void scrollableImageController::init(std::string aImage,std::string aTitle)
{
    //timeoutSec = defTimeoutSec;
    timeoutSec = getIdleTerminalTimeout();
    pressedButton = M_UNDEFINED_ALERT_BUTTON;
    view = new ScrollableImageView();
    view->setCancelRetcode(VC_EVT_RET_CANCEL);
    view->setPositiveButtonRetcode(VC_EVT_RET_YES);
    view->setPositiveButtonCaption(tr(UI_STR_ENTER_BUTTON));
    view->setNegativeButtonCaption(tr(UI_STR_BUTTON_CANCEL));
    view->setNegativeButtonRetcode(VC_EVT_RET_NO);
    view->setExtraButtonRetcode(VC_EVT_RET_EXTRA_BUTTON);
    view->setHeader(aTitle);
    view->Setimage(aImage);
    addView("main", view);
    setActiveViewByName("main");
}
scrollableImageController::~scrollableImageController() {
	// TODO Auto-generated destructor stub
}
int scrollableImageController::handleUIEvent(int retcode) {
	DBGF_TRACE("scrollableImageController:handleUIEvent = [%d]", retcode);

    int returnVal = ContinueExecution;

    switch (retcode) {
		// System values
		case vfigui::UI_ERR_WAIT_TIMEOUT:
			DBGF_TRACE("handleUIEvent skip this event (do nothing)")
			;
			break;
		case vfigui::UI_ERR_TIMEOUT: {
			setReturnType(VC_EVT_RET_TIMEOUT);
			returnVal = TerminateExecution;
			break;
		}
		case VC_EVT_RET_YES: {
				DBGF_TRACE("handleUIEvent: Positive button has been pressed");
				setReturnType(VC_EVT_RET_YES);
				returnVal = TerminateExecution;
			}
			break;
		case VC_EVT_RET_NO: {
				DBGF_TRACE("handleUIEvent: Negative button has been pressed");
				setReturnType(VC_EVT_RET_NO);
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
} /* namespace generic */
