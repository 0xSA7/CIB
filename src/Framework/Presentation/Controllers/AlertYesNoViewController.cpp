
#include "AlertYesNoViewController.h"

#include <log/liblog.h>
#include <html/gui_error.h>
#include <html/gui.h>
#include "Framework\Presentation\UI\Translation.h"
#include "Framework\Presentation\UI\UIDefines.h"
#include "Framework\Core\Events\BaseEvents.h"
#include "Framework\Presentation\Views\AlertYesNoView.h"

#include <unistd.h>

namespace generic {

const int positiveButtonRetcode = -113;
const int negativeButtonRetcode = -114;


AlertYesNoViewController::AlertYesNoViewController() : BViewController(view_controller::vcIDAlert) {
    init();
}

void AlertYesNoViewController::init() {
	AlertYesNoView *alertView = new AlertYesNoView();
    view = alertView;

    alertView->setPositiveButtonRetcode(VC_EVT_RET_YES);
    alertView->setNegativeButtonRetcode(VC_EVT_RET_NO);

	alertView->setNegativeButtonCaption("No");
	alertView->setPositiveButtonCaption("Yes");

	alertView->setIconType(QUESTION_ICON);
	
    timeoutSec = getIdleTerminalTimeout();

    addView("main", view);
    setActiveViewByName("main");
}

AlertYesNoViewController::~AlertYesNoViewController() {
    // view will be removed by parent
}

void AlertYesNoViewController::setTitle(const std::string &title) {
	view->setTitle(title);
}

void AlertYesNoViewController::setHeader(const std::string &header) {
    view->setHeader(header);
}

void AlertYesNoViewController::setMessage(const std::string &message) {
    view->setMessage(message);
}

int AlertYesNoViewController::handleUIEvent(int retcode) {
	DBGF_TRACE("AlertYesNoViewController:handleUIEvent = [%d]", retcode);

    int returnVal = ContinueExecution;

    switch (retcode) {
		// System values
		case vfigui::UI_ERR_WAIT_TIMEOUT:
			DBGF_TRACE("handleUIEvent skip this event (do nothing)")
			;
			break;
		case vfigui::UI_ERR_TIMEOUT: {
			setReturnType(VC_EVT_RET_TIMEOUT);
			DBGF_TRACE("handleUIEvent: VC_EVT_RET_TIMEOUT");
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

int AlertYesNoViewController::handleTimerEvent(long timerId) {
    DBGF_TRACE("received a timer event. handle %ld", timerId);
	setReturnType(VC_EVT_RET_TIMEOUT);
	DBGF_TRACE("handleTimerEvent: VC_EVT_RET_TIMEOUT");
    BaseEvents::getInstance()->stopTimer(mainTimeoutTimerId);
    return TerminateExecution;
}


void AlertYesNoViewController::setIconType(IconType iconType) {
	AlertYesNoView *alertView = dynamic_cast<AlertYesNoView *>(view);
	if(alertView)
		alertView->setIconType(iconType);
}

void AlertYesNoViewController::startTimers()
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


void AlertYesNoViewController::setTimeout(int timeoutSec)
{
    this->timeoutSec = timeoutSec;
}
}

