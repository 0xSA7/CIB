/*
 * TransactionNoEntryViewController.cpp
 *
 *  Created on: Jul 15, 2018
 *      Author: Hisham Zaher
 */

#include "TransactionNoEntryViewController.h"
#include <log/liblog.h>
#include <html/gui.h>
#include "sstream"
#include "AlertMessageViewController.h"
#include "Framework\Core\Utilities\string_utils.h"
#include "Framework\Presentation\UI\Translation.h"
#include "Framework\Presentation\UI\UIDefines.h"
#include "Framework\Presentation\Views\TextInputView.h"

const std::string TransactionNoEntryViewController::VIEW_ID = "trxIDInput";

TransactionNoEntryViewController::TransactionNoEntryViewController():
		BViewController(view_controller::vcTransactionIDVC) {
    mTransactionNo.clear();
    //backBttnName = generic::InputView::getBackBttnName();
    vfigui::uiSetPropertyString(vfigui::UI_PROP_DECIMAL_SEPARATOR, "");
    vfigui::uiSetPropertyString(vfigui::UI_PROP_THOUSANDS_SEPARATOR, "");
    init();
}

void TransactionNoEntryViewController::init() {
    DBGF_TRACE("TransactionNoEntryViewController::init. Create a view object");

    //AmountEntryView *view = new AmountEntryView("AmountEntry", viewTitle,
    //viewMessage, "SimpleInputScreen.html");
    presentation::TextInputView *pView = new presentation::TextInputView();
    addView(VIEW_ID, pView);
    setActiveViewByName(VIEW_ID);

    pView->setPositiveButtonCaption(tr(UI_STR_ENTER_BUTTON));
    pView->setPositiveButtonRetcode(VC_EVT_RET_VALUE);
    pView->setNegativeButtonCaption(tr(UI_STR_BUTTON_CANCEL));
    pView->setNegativeButtonRetcode(VC_EVT_RET_CANCEL);
    pView->setBackButtonRetcode(VC_EVT_RET_INVALID);
    pView->setCancelButtonRetcode(VC_EVT_RET_CANCEL);
    pView->setClearButtonRetcode(VC_EVT_RET_CLEAR);
    pView->setInputDataType(presentation::INPUT_NUMBERS);
    pView->setMaxSize(INPUT_FIELD_SIZE);
    pView->setInputSize(INPUT_FIELD_SIZE);
    pView->setHeader(tr(UI_STR_ENTER_TRXNO));

    //this->eventMask = EVENT_KBD | EVENT_USER;
}

TransactionNoEntryViewController::~TransactionNoEntryViewController() {
	// TODO Auto-generated destructor stub
}
int TransactionNoEntryViewController::handleUIEvent(int returnCode) {
    int returnValue = ContinueExecution;

    DBGF_TRACE("returnCode: %d", returnCode);
    switch (returnCode) {
        case VC_EVT_RET_WAIT_TIMEOUT: {
            DBGF_TRACE("IdleVC::handleEvent getting return code is timed out. Probably there is no return code at all. Work around: skip this event (do nothing)");
            break;
        }
        case VC_EVT_RET_TIMEOUT: {
            DBGF_TRACE("Do some stuff when timeout has happened");
            returnValue = TerminateExecution;
            setReturnType(VC_EVT_RET_TIMEOUT);
            break;
        }

        case VC_EVT_RET_BACK_BUTTON: {
            DBGF_TRACE("Do some stuff when Back key has been pressed");
            returnValue = TerminateExecution;
            setReturnType(VC_EVT_RET_BACK_BUTTON);
            break;
        }

        case VC_EVT_RET_CANCEL: {
            DBGF_TRACE("Do some stuff when Cancel key has been pressed");
            returnValue = TerminateExecution;
            setReturnType(VC_EVT_RET_CANCEL);
            break;
        }

        case VC_EVT_RET_CLEAR: {
        	presentation::TextInputView *pView = getCurrentView();
            std::string str = pView->getDataStr();
            str = utility::stripLastChar(str);

            pView->setDataStr(str);
            scheduleRefreshView();
            break;
        }

        case VC_EVT_RET_VALUE: {
            DBGF_TRACE("Do some stuff when Enter key has been pressed");

            presentation::TextInputView *view = getCurrentView();
            unsigned long long lTransactionNo=0L ;
            std::string r_TransactionNo = view->getDataStr();

            utility::strtoull(r_TransactionNo.c_str(), &lTransactionNo, 10);
            DBGF_TRACE("Amount received from the view = %s# %lu# ", r_TransactionNo.c_str(), lTransactionNo);

            if (lTransactionNo >0 && lTransactionNo < 999999999999) {
            	mTransactionNo= r_TransactionNo;
                returnValue = TerminateExecution;
                setReturnType(VC_EVT_RET_VALUE);
                break;
            }

                generic::AlertMessageViewController::displayWarning(title, tr(UI_STR_INVALID_AMOUNT));


            scheduleRefreshView();
            break;
        }

        case VC_EVT_RET_INVALID: {
            scheduleRefreshView();
            break;
        }

        default: {
            DBGF_TRACE("Do some stuff when Other key has been pressed");
            returnValue = TerminateExecution;
            setReturnType(VC_EVT_RET_INVALID);
            break;
        }
    }

    return returnValue;
}

std::string TransactionNoEntryViewController::getTransactionNo() const {
    return this->mTransactionNo;
}

void TransactionNoEntryViewController::setTransactionNo(unsigned long long aTransactionNo) {
	std::stringstream displayTransactionNo;
	displayTransactionNo << (long)aTransactionNo;
	presentation::TextInputView *pView = getCurrentView();
    pView->setDataStr(displayTransactionNo.str());
}

presentation::TextInputView* TransactionNoEntryViewController::getCurrentView() {
    BaseView *view = getView(TransactionNoEntryViewController::VIEW_ID);

    return (dynamic_cast<presentation::TextInputView*> (view));
}

void TransactionNoEntryViewController::setTitle(const std::string &title) {
    this->title = title;
    presentation::TextInputView *pView = getCurrentView();
    pView->setTitle(title);
}

void TransactionNoEntryViewController::setHeader(const std::string &header) {
	presentation::TextInputView *pView = getCurrentView();
    pView->setHeader(header);
}

void TransactionNoEntryViewController::setMessage(const std::string &message) {
	presentation::TextInputView *pView = getCurrentView();
    pView->setMessage(message);
}

void TransactionNoEntryViewController::setMaxLength() {
	presentation::TextInputView *pView = getCurrentView();
    pView->setMaxSize(INPUT_FIELD_SIZE);
    pView->setInputSize(INPUT_FIELD_SIZE);
}
