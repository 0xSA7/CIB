/*
 * File: AmountEntryViewController.cpp
 * Creation Date: 04/10/2014
 * Author: Manoj Gupta
 *
 * Description: This VC is for handling the amount entry transactions on the 
 *              terminal.
 */

#include <log/liblog.h>
#include <html/gui.h>
#include "sstream"
#include "AmountEntryViewController.h"
#include "AlertMessageViewController.h"
#include "Framework\Core\Utilities\string_utils.h"
#include "Framework\Presentation\UI\Translation.h"
#include "Framework\Presentation\UI\UIDefines.h"
#include "Framework\Core\Shared\Amount.h"
#include "Framework\Presentation\Views\TextInputView.h"

//REGISTER_VC2(AmountEntryViewController, view_controller::vcIDAmountEntry)

const std::string AmountEntryViewController::VIEW_ID = "amtIDInput";

AmountEntryViewController::AmountEntryViewController() :
        BViewController(view_controller::vcIDAmountEntry) {
    amount = 0;
    minAmount = 0;
    maxAmount = 0;
    //backBttnName = generic::InputView::getBackBttnName();
    vfigui::uiSetPropertyString(vfigui::UI_PROP_DECIMAL_SEPARATOR, ".");
    vfigui::uiSetPropertyString(vfigui::UI_PROP_THOUSANDS_SEPARATOR, ",");
    init();
}

void AmountEntryViewController::init() {
    DBGF_TRACE("AmountEntryViewController::init. Create a view object");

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
    pView->setInputDataType(presentation::INPUT_AMOUNT);
    pView->setMaxSize(INPUT_FIELD_SIZE);
    pView->setInputSize(INPUT_FIELD_SIZE);
    pView->setInputPrefix(common::Amount::GetCurrencySymbol());

    pView->setTitle("Transaction:");
    pView->setMessage("Enter to continue");

    pView->setHeader(tr(UI_STR_ENTER_AMOUNT));



    //this->eventMask = EVENT_KBD | EVENT_USER;
}

AmountEntryViewController::~AmountEntryViewController() {

}

int AmountEntryViewController::handleUIEvent(int returnCode) {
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
            std::string r_amount = view->getDataStr();

            utility::strtoull(r_amount.c_str(), &amount, 10);
            DBGF_TRACE("Amount received from the view = %s# %lu# %lu# %lu#", r_amount.c_str(), amount, minAmount, maxAmount);

            if (amount >= minAmount && amount <= maxAmount) {
                returnValue = TerminateExecution;
                setReturnType(VC_EVT_RET_VALUE);
                break;
            }

            if (amount < minAmount)
                generic::AlertMessageViewController::displayWarning(title, tr(UI_STR_INVALID_AMOUNT));
            else if (amount > maxAmount)
                generic::AlertMessageViewController::displayWarning(title, tr(UI_STR_EXCEEDS_LIMIT));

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

unsigned long long AmountEntryViewController::getAmount() const {
    return this->amount;
}

void AmountEntryViewController::setAmount(unsigned long long amount) {
	std::stringstream displayAmount;
	displayAmount << (long)amount;
	presentation::TextInputView *pView = getCurrentView();
    pView->setDataStr(displayAmount.str());
}

void AmountEntryViewController::setMinAmount(unsigned long long minAmount) {
    this->minAmount = minAmount;
}

void AmountEntryViewController::setMaxAmount(unsigned long long maxAmount) {
    this->maxAmount = maxAmount;
}

void AmountEntryViewController::setCurrencySymbol(std::string currencySymbol) {
	presentation::TextInputView *view = getCurrentView();
    view->setInputPrefix(common::Amount::GetCurrencySymbol());
}

presentation::TextInputView* AmountEntryViewController::getCurrentView() {
    BaseView *view = getView(VIEW_ID);

    return (dynamic_cast<presentation::TextInputView*> (view));
}

void AmountEntryViewController::setTitle(const std::string &title) {
    this->title = title;
    presentation::TextInputView *pView = getCurrentView();
    pView->setTitle(title);
}

void AmountEntryViewController::setHeader(const std::string &header) {
	presentation::TextInputView *pView = getCurrentView();
    pView->setHeader(header);
}

void AmountEntryViewController::setMessage(const std::string &message) {
	presentation::TextInputView *pView = getCurrentView();
    pView->setMessage(message);
}

void AmountEntryViewController::setMaxLength(short maxLength) {
	presentation::TextInputView *pView = getCurrentView();
    pView->setMaxSize(maxLength);
    pView->setInputSize(maxLength);
}
