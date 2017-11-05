/*
 * NIIViewController.cpp
 *
 *  Created on: 05-May-2014
 *      Author: Vinnoth_K1
 */
#include <log/liblog.h>
#include <html/gui.h>

#include "NIIViewController.h"
#include "Framework\AppComponents\AppComponents.h"
#include "Framework\Presentation\UI\UIDefines.h"
#include "Framework\Presentation\UI\Translation.h"
#include "Framework\Core\PlatformSpecific\EventNames.h"
#include "Framework\Presentation\Views\DataEntryView.h"
#include "Framework\Presentation\Views\InputView.h"
#include "Framework\Presentation\Views\TextInputView.h"

const std::string NIIViewId = "NIIViewId";
const std::string mainTimeoutTimerId = "NIITimerId";

NIIViewController::NIIViewController() :
            BViewController(view_controller::vcIDNII) {
	title = "";
	timeoutSec = 0;
}

NIIViewController::~NIIViewController() {

}

void NIIViewController::init() {
	presentation::TextInputView *pView = new presentation::TextInputView(NIIViewId);

    pView->setInputPrecision(0);
    pView->setInputDataType(presentation::INPUT_NUMBERS);
    pView->setTitle(title);
    pView->setHeader(tr(UI_STR_NII));
    pView->setClearButtonRetcode(VC_EVT_RET_CLEAR);
    pView->setCancelButtonRetcode(VC_EVT_RET_CANCEL);
    pView->setPositiveButtonCaption(tr(UI_STR_NEXT));
    pView->setPositiveButtonRetcode(VC_EVT_RET_VALUE);
    pView->setBackButtonRetcode(VC_EVT_RET_BACK_BUTTON);
    pView->setMaxSize(NIISize);
    pView->setPlaceholder(generic::placeholderNII);

    std::string NII = AppComponents::getInstance()->getNetworkProfile()->GetNII();
    pView->setDataStr(NII);

    addView(NIIViewId, pView);

    setActiveViewByName(NIIViewId);

    this->eventMask = EVENT_USER;
}

int NIIViewController::handleUIEvent(int retcode) {
    int retValue = ContinueExecution;
    
    switch (retcode) {
        case VC_EVT_RET_WAIT_TIMEOUT:
            DBGF_TRACE("handleUIEvent Work around: skip this event (do nothing)")
            ;
            break;

        case VC_EVT_RET_TIMEOUT:
            setReturnType(VC_EVT_RET_TIMEOUT);
            retValue = TerminateExecution;
            break;

        case VC_EVT_RET_VALUE: {
            BaseView *view = getActiveView();
            presentation::TextInputView *dataView = dynamic_cast<presentation::TextInputView*> (view);
            if(dataView)
                AppComponents::getInstance()->getNetworkProfile()->SetNII(dataView->getDataStr().c_str());
            setReturnType(VC_EVT_RET_VALUE);
            retValue = TerminateExecution;
            break;
        }

        case VC_EVT_RET_CANCEL:
            setReturnType(VC_EVT_RET_CANCEL);
            retValue = TerminateExecution;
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

    DBGF_TRACE("retValue: %d", retValue);
    return retValue;
}

int NIIViewController::handleTimerEvent(long timerHandle) {
    DBGF_TRACE("handleTimerEvent: empty handler for %ld timer", timerHandle);
    return ContinueExecution ;
}

void NIIViewController::setTitle(std::string title) {
    this->title = title;
}
