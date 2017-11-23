/*
 * StaticIPConfigViewController.cpp
 *
 *  Created on: 04-May-2014
 *      Author: Vinnoth_K1
 */
#include <log/liblog.h>
#include <html/gui.h>

#include "StaticIPConfigViewController.h"

#include "Framework\AppComponents\AppComponents.h"

#include "Framework\Presentation\UI\UIDefines.h"
#include "Framework\Presentation\UI\Translation.h"
#include "Framework\Core\PlatformSpecific\EventNames.h"
#include "Framework\Presentation\Views\DataEntryView.h"
#include "Framework\Presentation\Views\InputView.h"
#include "Framework\Presentation\Views\TextInputView.h"
#include "AlertMessageViewController.h"

#include <typeinfo>

enum staticSettings {
    TERMINAL_IP_ENTERED = VC_EVT_RET_MAX_AFC_VALUE,
    SUBNET_MASK_ENTERED,
    GATEWAY_ENTERED,
    PRIMARY_DNS_ENTERED,
    SECONDARY_DNS_ENTERED
};

const std::string TerminalIPViewId = "TerminalIPViewId";
const std::string SubnetMaskViewId = "SubnetMaskViewId";
const std::string GatewayViewId = "GatewayViewId";
const std::string PrimaryDNSViewId = "PrimaryDNSViewId";
const std::string SecondaryDNSViewId = "SecondaryDNSViewId";
const std::string mainTimeoutTimerId = "StaticIPConfigTimerId";

const std::string IP_INPUTS = "0123456789.";

StaticIPConfigViewController::StaticIPConfigViewController() :
                                MenuViewController(view_controller::vcIDStaticIPConfig) {
    timeoutSec = 30;

    title = "";
}

StaticIPConfigViewController::~StaticIPConfigViewController() {
}

void StaticIPConfigViewController::init() {
    initTerminalIP();
    initSubnetMask();
    initGateway();
    initPrimaryDNS();
    initSecondaryDNS();

    setActiveViewByName(TerminalIPViewId);
    this->eventMask = EVENT_USER;
}

int StaticIPConfigViewController::handleMenuEvent(int retcode) {
    std::string data;
    int retValue = ContinueExecution;

    switch (retcode) {
        case VC_EVT_RET_WAIT_TIMEOUT:
            DBGF_TRACE("handleUIEvent Work around: skip this event (do nothing)");
            break;

        case VC_EVT_RET_TIMEOUT:
            setReturnType(VC_EVT_RET_TIMEOUT);
            retValue = TerminateExecution;
            break;

        case TERMINAL_IP_ENTERED:
            data = getDataFromView();
            if (!utility::ValidateIPString(data)) {
                generic::AlertMessageViewController::displayError(title, tr(UI_STR_INVALID_IP));
                this->scheduleRefreshView();
                break;
            }
			AppComponents::getInstance()->getNetworkProfile()->SetTerminalIP(data.c_str(), MEDIA_ETHERNET);
            setActiveViewByName(GatewayViewId);
            break;

        case GATEWAY_ENTERED:
            data = getDataFromView();
            if (!utility::ValidateIPString(data)) {
                generic::AlertMessageViewController::displayError(title, tr(UI_STR_INVALID_IP));
                this->scheduleRefreshView();
                break;
            }
			AppComponents::getInstance()->getNetworkProfile()->SetGatewayIP(data.c_str(), MEDIA_ETHERNET);
            setActiveViewByName(SubnetMaskViewId);
            break;

        case SUBNET_MASK_ENTERED:
            data = getDataFromView();
            if (!utility::ValidateIPString(data)) {
                generic::AlertMessageViewController::displayError(title, tr(UI_STR_INVALID_IP));
                this->scheduleRefreshView();
                break;
            }
			AppComponents::getInstance()->getNetworkProfile()->SetSubmnetMask(data.c_str(), MEDIA_ETHERNET);
            setActiveViewByName(PrimaryDNSViewId);
            break;

        case PRIMARY_DNS_ENTERED:
            data = getDataFromView();
            if (!utility::ValidateIPString(data)) {
                generic::AlertMessageViewController::displayError(title, tr(UI_STR_INVALID_IP));
                this->scheduleRefreshView();
                break;
            }
			AppComponents::getInstance()->getNetworkProfile()->SetPrimaryDNS(data.c_str(), MEDIA_ETHERNET);
            setActiveViewByName(SecondaryDNSViewId);
            break;

        case SECONDARY_DNS_ENTERED:
            data = getDataFromView();
            if (!utility::ValidateIPString(data)) {
                generic::AlertMessageViewController::displayError(title, tr(UI_STR_INVALID_IP));
                this->scheduleRefreshView();
                break;
            }
			AppComponents::getInstance()->getNetworkProfile()->SetSecondaryDNS(data.c_str(), MEDIA_ETHERNET);
            setReturnType(VC_EVT_RET_VALUE);
            retValue = TerminateExecution;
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

        default: {
            DBGF_TRACE("handleUIEvent unexpected retcode. refreshing...");
            scheduleRefreshView();
        }
    }
    return retValue;
}

int StaticIPConfigViewController::handleTimerEvent(long timerHandle) {
    DBGF_TRACE("handleTimerEvent: empty handler for %ld timer", timerHandle);
    return ContinueExecution ;
}



void StaticIPConfigViewController::initTerminalIP() {
	presentation::TextInputView *pView = new presentation::TextInputView(TerminalIPViewId);

    pView->setTitle(title);
    pView->setHeader(tr(UI_STR_ENTER_TERMINAL_IP));

    pView->setClearButtonRetcode(VC_EVT_RET_CLEAR_SINGLE_CHAR);
    pView->setCancelButtonRetcode(VC_EVT_RET_CANCEL);
    pView->setPositiveButtonCaption(tr(UI_STR_NEXT));
    pView->setPositiveButtonRetcode(TERMINAL_IP_ENTERED);
    pView->setBackButtonRetcode(VC_EVT_RET_BACK_BUTTON);


    pView->setInputDataType(presentation::INPUT_IP);
    pView->setPlaceholder(generic::placeholderIP);

    addView(pView->getID(), pView);

    std::string terminalIP = AppComponents::getInstance()->getNetworkProfile()->GetTerminalIP(MEDIA_ETHERNET);
    pView->setDataStr(terminalIP);
}

void StaticIPConfigViewController::initSubnetMask() {
	presentation::TextInputView *pView = new presentation::TextInputView(SubnetMaskViewId);

    pView->setTitle(title);
    pView->setHeader(tr(UI_STR_ENTER_SUBNET_MASK));

    pView->setClearButtonRetcode(VC_EVT_RET_CLEAR_SINGLE_CHAR);
    pView->setCancelButtonRetcode(VC_EVT_RET_CANCEL);
    pView->setPositiveButtonRetcode(SUBNET_MASK_ENTERED);
    pView->setBackButtonRetcode(VC_EVT_RET_BACK_BUTTON);
    pView->setPositiveButtonCaption(tr(UI_STR_NEXT));

    pView->setInputDataType(presentation::INPUT_IP);
    pView->setPlaceholder(generic::placeholderIP);

    addView(pView->getID(), pView);

    std::string subnetMask = AppComponents::getInstance()->getNetworkProfile()->GetSubmnetMask(MEDIA_ETHERNET);
    pView->setDataStr(subnetMask);
}

void StaticIPConfigViewController::initGateway() {
	presentation::TextInputView *pView = new presentation::TextInputView(GatewayViewId);

    pView->setTitle(title);
    pView->setHeader(tr(UI_STR_ENTER_GATEWAY_IP));

    pView->setClearButtonRetcode(VC_EVT_RET_CLEAR_SINGLE_CHAR);
    pView->setCancelButtonRetcode(VC_EVT_RET_CANCEL);
    pView->setPositiveButtonRetcode(GATEWAY_ENTERED);
    pView->setBackButtonRetcode(VC_EVT_RET_BACK_BUTTON);
    pView->setPositiveButtonCaption(tr(UI_STR_NEXT));

    pView->setInputDataType(presentation::INPUT_IP);
    pView->setPlaceholder(generic::placeholderIP);

    addView(pView->getID(), pView);

    std::string gatewayIP = AppComponents::getInstance()->getNetworkProfile()->GetGatewayIP(MEDIA_ETHERNET);
    pView->setDataStr(gatewayIP);
}

void StaticIPConfigViewController::initPrimaryDNS() {
	presentation::TextInputView *pView = new presentation::TextInputView(PrimaryDNSViewId);

    pView->setTitle(title);
    pView->setHeader(tr(UI_STR_ENTER_PRIMARY_DNS));

    pView->setClearButtonRetcode(VC_EVT_RET_CLEAR_SINGLE_CHAR);
    pView->setCancelButtonRetcode(VC_EVT_RET_CANCEL);
    pView->setPositiveButtonRetcode(PRIMARY_DNS_ENTERED);
    pView->setBackButtonRetcode(VC_EVT_RET_BACK_BUTTON);
    pView->setPositiveButtonCaption(tr(UI_STR_NEXT));

    pView->setInputDataType(presentation::INPUT_IP);
    pView->setPlaceholder(generic::placeholderIP);

    addView(pView->getID(), pView);

    std::string primaryDNS = AppComponents::getInstance()->getNetworkProfile()->GetPrimaryDNS(MEDIA_ETHERNET);
    pView->setDataStr(primaryDNS);
}

void StaticIPConfigViewController::initSecondaryDNS() {
	presentation::TextInputView *pView = new presentation::TextInputView(SecondaryDNSViewId);

    pView->setTitle(title);
    pView->setHeader(tr(UI_STR_ENTER_SECONDARY_DNS));

    pView->setClearButtonRetcode(VC_EVT_RET_CLEAR_SINGLE_CHAR);
    pView->setCancelButtonRetcode(VC_EVT_RET_CANCEL);
    pView->setPositiveButtonRetcode(SECONDARY_DNS_ENTERED);
    pView->setBackButtonRetcode(VC_EVT_RET_BACK_BUTTON);
    pView->setPositiveButtonCaption(tr(UI_STR_NEXT));

    pView->setInputDataType(presentation::INPUT_IP);
    pView->setPlaceholder(generic::placeholderIP);

    addView(pView->getID(), pView);

    std::string secondaryDNS = AppComponents::getInstance()->getNetworkProfile()->GetSecondaryDNS(MEDIA_ETHERNET);
    pView->setDataStr(secondaryDNS);
}

std::string StaticIPConfigViewController::getDataFromView() {
    std::string dataStr = "";
    BaseView *view = getActiveView() ;

    DBGF_TRACE("The view id = %s", view->getID().c_str());

   // if (typeid(*view) == typeid(presentation::TextInputView*/*generic::InputView*/)) {
        /*generic::InputView*/ presentation::TextInputView *dataView = dynamic_cast<presentation::TextInputView*> (view);//dynamic_cast<generic::InputView*> (view);
        if(dataView)
        {
            dataStr = dataView->getDataStr();
            DBGF_TRACE("The data is = %s", dataStr.c_str());
        }
    //}
    else
    	 DBGF_TRACE("typeid(*view) != typeid2(generic::InputView)");

    return dataStr;
}

void StaticIPConfigViewController::setTitle(std::string title) {
    this->title = title;
}
