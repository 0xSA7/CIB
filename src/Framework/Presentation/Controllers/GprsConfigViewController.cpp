/*
 * GprsConfigViewController.cpp
 *
 *  Created on: 05-May-2014
 *      Author: Vinnoth_K1
 */
#ifdef _VRXEVO
#include <svc_net.h>
#endif
#include <log/liblog.h>
#include <html/gui.h>
#include "GprsConfigViewController.h"
#include "Framework\AppComponents\AppComponents.h"
#include "Framework\Presentation\UI\UIDefines.h"
#include "Framework\Presentation\UI\Translation.h"
#include "Framework\Core\PlatformSpecific\EventNames.h"
#include "Framework\Presentation\Views\DataEntryView.h"
#include "Framework\Presentation\Views\ButtonsView.h"
#include "Framework\Presentation\Views\InputView.h"
#include "Framework\Presentation\Views\TextInputView.h"

#include <typeinfo>

enum GprsSettings {
    // Events
    PHONE_NUMBER_ENTERED = VC_EVT_RET_MAX_AFC_VALUE,
    APN_ENTERED,
    USERNAME_ENTERED,
    PASSWORD_ENTERED
};

const std::string GprsPhoneNumberViewId = "GprsPhoneNumberViewId";
const std::string GprsAPNViewId = "GprsAPNViewId";
const std::string GPRSUsernameViewId = "GPRSUsernameViewId";
const std::string GPRSPasswordViewId = "GPRSPasswordViewId";
const std::string mainTimeoutTimerId = "GPRSConfigTimerId";

GprsConfigViewController::GprsConfigViewController() :
        MenuViewController(view_controller::vcIDGPRSConfig) {
	timeoutSec = 30;
}

GprsConfigViewController::~GprsConfigViewController() {
}

void GprsConfigViewController::init() {
    initPhoneNumber();
    initAPN();
    initUsername();
    initPassword();

    setActiveViewByName(GprsPhoneNumberViewId);
    this->eventMask = EVENT_USER;
}

int GprsConfigViewController::handleTimerEvent(long timerHandle) {
    DBGF_TRACE("handleTimerEvent: empty handler for %ld timer", timerHandle);
    return ContinueExecution ;
}

void GprsConfigViewController::initPhoneNumber() {
	presentation::TextInputView *pView = new presentation::TextInputView(GprsPhoneNumberViewId);
    pView->setInputDataType(presentation::INPUT_PHONE_NO);
    pView->setTitle(title);
    pView->setHeader(tr(UI_STR_PHONE_NO));
    pView->setClearButtonRetcode(VC_EVT_RET_CLEAR);
    pView->setCancelButtonRetcode(VC_EVT_RET_CANCEL);
    pView->setPositiveButtonCaption(tr(UI_STR_NEXT));
    pView->setPositiveButtonRetcode(PHONE_NUMBER_ENTERED);
    pView->setBackButtonRetcode(VC_EVT_RET_BACK_BUTTON);

    vfigui::uiSetPropertyString(vfigui::UI_PROP_THOUSANDS_SEPARATOR, "");
    vfigui::uiSetPropertyString(vfigui::UI_PROP_DECIMAL_SEPARATOR, "");

    addView(GprsPhoneNumberViewId, pView);

    pView->setInputPrecision(0);
    pView->setMaxSize(20);

    std::string phoneNumber = AppComponents::getInstance()->getNetworkProfile()->GetPhoneNumber();
    pView->setDataStr(phoneNumber);
}

void GprsConfigViewController::initAPN() {
	presentation::TextInputView *pView = new presentation::TextInputView(GprsAPNViewId);
    pView->setTitle(title);
    pView->setHeader(tr(UI_STR_GPRS_ENTER_APN));
    addView(GprsAPNViewId, pView);

    pView->setClearButtonRetcode(VC_EVT_RET_CLEAR);
    pView->setCancelButtonRetcode(VC_EVT_RET_CANCEL);
    pView->setPositiveButtonCaption(tr(UI_STR_NEXT));
    pView->setPositiveButtonRetcode(APN_ENTERED);
    pView->setBackButtonRetcode(VC_EVT_RET_BACK_BUTTON);

    pView->setInputPrecision(0);
    pView->setMaxSize(20);
    std::string apnpath;
    apnpath = AppComponents::getInstance()->getNetworkProfile()->GetAPN();
    DBGF_TRACE("APN PATH IS IS [%s]",apnpath.c_str());
    pView->setDataStr(apnpath);
    vfigui::uiSetPropertyString(vfigui::UI_PROP_THOUSANDS_SEPARATOR, "");

}

void GprsConfigViewController::initUsername() {
    vfigui::uiSetPropertyString(vfigui::UI_PROP_THOUSANDS_SEPARATOR, "");

    presentation::TextInputView *pView = new presentation::TextInputView(GPRSUsernameViewId);
    pView->setTitle(title);
    pView->setHeader(tr(UI_STR_GPRS_ENTER_USERNAME));

    pView->setClearButtonRetcode(VC_EVT_RET_CLEAR);
    pView->setCancelButtonRetcode(VC_EVT_RET_CANCEL);
    pView->setPositiveButtonCaption(tr(UI_STR_NEXT));
    pView->setPositiveButtonRetcode(USERNAME_ENTERED);
    pView->setBackButtonRetcode(VC_EVT_RET_BACK_BUTTON);
    std::string userName = AppComponents::getInstance()->getNetworkProfile()->GetUserName();
    pView->setDataStr(userName);
    pView->setInputPrecision(0);
    pView->setMaxSize(30);

    addView(pView->getID(), pView);
}

void GprsConfigViewController::initPassword() {
    vfigui::uiSetPropertyString(vfigui::UI_PROP_THOUSANDS_SEPARATOR, "");

    presentation::TextInputView *pView = new presentation::TextInputView(GPRSPasswordViewId);
    pView->setTitle(title);
    pView->setHeader(tr(UI_STR_GPRS_ENTER_PASSWORD));

    pView->setClearButtonRetcode(VC_EVT_RET_CLEAR);
    pView->setCancelButtonRetcode(VC_EVT_RET_CANCEL);
    pView->setPositiveButtonCaption(tr(UI_STR_NEXT));
    pView->setPositiveButtonRetcode(PASSWORD_ENTERED);
    pView->setBackButtonRetcode(VC_EVT_RET_BACK_BUTTON);
    pView->setNegativeButtonCaption(tr(UI_STR_BUTTON_CANCEL));
    pView->setNegativeButtonRetcode(VC_EVT_RET_CANCEL);

    pView->setMaxSize(30);
    pView->setInputDataType(presentation::INPUT_PASSWORD_NUMBERS);

    addView(pView->getID(), pView);
}

std::string GprsConfigViewController::getDataFromView() {
    std::string dataStr = "";
    BaseView *view = getActiveView();

    DBGF_TRACE("getDataFromView id = %s", view->getID().c_str());

    presentation::TextInputView *dataView = dynamic_cast<presentation::TextInputView*> (view);
    if(dataView) {
        dataStr = dataView->getDataStr();
        DBGF_TRACE("The data is = %s", dataStr.c_str());
    }
		
    return dataStr;
}

int GprsConfigViewController::handleMenuEvent(int retcode) {
    std::string data = "";
    int retValue = ContinueExecution;
    switch (retcode) {
        // case options
        case VC_EVT_RET_WAIT_TIMEOUT:
            DBGF_TRACE("handleUIEvent Work around: skip this event (do nothing)");
            break;

        case VC_EVT_RET_TIMEOUT:
            setReturnType(VC_EVT_RET_TIMEOUT);
            retValue = TerminateExecution;
            break;

        case PHONE_NUMBER_ENTERED:
            data = getDataFromView();
            AppComponents::getInstance()->getNetworkProfile()->SetPhoneNumber(data.c_str());
            setActiveViewByName(GprsAPNViewId);
            break;

        case USERNAME_ENTERED:
            data = getDataFromView();
			AppComponents::getInstance()->getNetworkProfile()->SetUserName(data.c_str());
            setActiveViewByName(GPRSPasswordViewId);
            break;

        case PASSWORD_ENTERED:
            data = getDataFromView();
			AppComponents::getInstance()->getNetworkProfile()->SetPassword(data.c_str());
            setReturnType(VC_EVT_RET_VALUE);
            retValue = TerminateExecution;
            break;

        case APN_ENTERED:
            data = getDataFromView();
			AppComponents::getInstance()->getNetworkProfile()->SetAPN(data.c_str());
            setActiveViewByName(GPRSUsernameViewId);
            break;

        case VC_EVT_RET_CANCEL:
            setReturnType(VC_EVT_RET_CANCEL);
            retValue = TerminateExecution;
            break;

        case VC_EVT_RET_CLEAR_SINGLE_CHAR: {
            generic::InputView::handleSingleCharClear(this->getActiveView());
            scheduleRefreshView();
            break;
        }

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
    return retValue;
}

void GprsConfigViewController::setTitle(std::string title) {
    this->title = title;
}
