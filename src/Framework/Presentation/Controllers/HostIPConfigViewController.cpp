/*
 * HostIPConfigViewController.cpp
 *
 *  Created on: 05-May-2014
 *      Author: Vinnoth_K1
 */
#ifdef _VRXEVO
#include <svc_net.h>
#endif
#include <log/liblog.h>
#include <com/libcom.h>
#include <html/gui.h>

#include "HostIPConfigViewController.h"
#include "Framework\Presentation\UI\UIDefines.h"
#include "Framework\Presentation\UI\Translation.h"
#include "Framework\Core\PlatformSpecific\EventNames.h"
#include "Framework\Presentation\Views\DataEntryView.h"


#include "Framework\Presentation\Views\ButtonsView.h"
#include "Framework\Presentation\Views\InputView.h"
#include "AlertMessageViewController.h"
#include "Framework\AppComponents\AppComponents.h"
#include "Framework\Presentation\Views\ButtonListView.h"
#include "Framework\Presentation\Views\TextInputView.h"
/*
#include "Framework/AppComponents/Config/IConfigProvider.h"
#include "Framework/AppComponents/Config/keys.h"
#include "Framework/AppComponents/Config/keys_comms.h"
*/
#include <typeinfo>

enum hostIP
{
    IP_TYPE_IP = 0,
    IP_TYPE_URL,
    IP_ENTERED,
    URL_ENTERED,
    PORT_ENTERED,
    USE_SSL_YES,
    USE_SSL_NO,

    CLEAR,
    RETURN,
    CLEAR_SINGLE_CHAR
};

const std::string IPTypeViewId = "IPTypeViewId";
const std::string IPViewId = "IPViewId";
const std::string URLViewId = "URLViewId";
const std::string PortViewId = "PortViewId";
const std::string UseSSLViewId = "UseSSLViewId";
const std::string mainTimeoutTimerId = "HostIPConfigTimerId";

const std::string NUM_INPUTS = "0123456789";
const std::string IP_INPUTS = "0123456789.";

HostIPConfigViewController::HostIPConfigViewController() :
                                MenuViewController(view_controller::vcIDHostIPConfig)
{
    timeoutSec = 30;
	/*
    cMgr = getConfigManager();

    // Fix for coverity
    if (cMgr == NULL)
        return;

    cMgr->get(config::CONFIG_TERMINAL_USER_ENTRY_TIMEOUT, timeoutSec);
    if(timeoutSec <= 0)
        timeoutSec = 30;
		*/

	UseSSL = false;
}

HostIPConfigViewController::~HostIPConfigViewController()
{
  //  IdleEngine::getInstance()->cancelTimer(mainTimeoutTimerId);
}

void HostIPConfigViewController::init()
{
	initIpMedia();
    initIPType();
    initIP();
    initURL();
    initPort();
    initUseSSL();
    setActiveViewByName(IPViewId);
    this->eventMask = EVENT_USER;
}

void HostIPConfigViewController::initIpMedia()
{
    int m_SupportedCommsInterfaces = 0;
    enum com_ErrorCodes comErrno;
    primaryMedia = MEDIA_ETHERNET;

    primaryMedia = AppComponents::getInstance()->getNetworkProfile()->GetCurrentMedia();
}

int HostIPConfigViewController::handleMenuEvent(int retcode)
{
    std::string data = "";
    int retValue = ContinueExecution;
    switch (retcode)
    {
        case VC_EVT_RET_WAIT_TIMEOUT:
            DBGF_TRACE("handleUIEvent Work around: skip this event (do nothing)");
            break;

        case VC_EVT_RET_TIMEOUT:
            setReturnType(VC_EVT_RET_TIMEOUT);
            retValue = TerminateExecution;
            break;

        case IP_ENTERED:
        {
            data = getDataFromView();
            std::string upperData = data;
            utility::toUpper(upperData);
            if (0 != upperData.compare(0, 4, "HTTP") && !utility::ValidateIPString(data))
            {
                generic::AlertMessageViewController::displayError(title, tr(UI_STR_INVALID_IP));
                this->scheduleRefreshView();
                break;
            }
			AppComponents::getInstance()->getNetworkProfile()->SetHostURL(data.c_str(), primaryMedia.c_str()); 
			strIP = data;
            setActiveViewByName(PortViewId);
            break;
        }

        case URL_ENTERED:
            data = getDataFromView();
			AppComponents::getInstance()->getNetworkProfile()->SetHostURL(data.c_str(), primaryMedia.c_str()); 
			strIP = data;
            setActiveViewByName(PortViewId);
            break;

        case PORT_ENTERED:
            data = getDataFromView();
			AppComponents::getInstance()->getNetworkProfile()->SetHostPort(data.c_str()); 
			strPort = data;
            setActiveViewByName(UseSSLViewId);
            break;

        case USE_SSL_YES:
            data="1";
			AppComponents::getInstance()->getNetworkProfile()->SetSSLEnabled(data.c_str()); 
            setReturnType(VC_EVT_RET_VALUE);
            retValue = TerminateExecution;
			UseSSL = true;
            break;

        case USE_SSL_NO:
            data="0";
			AppComponents::getInstance()->getNetworkProfile()->SetSSLEnabled(data.c_str()); 
            setReturnType(VC_EVT_RET_VALUE);
            retValue = TerminateExecution;
			UseSSL = false;

			DBGF_TRACE("SSL NO-Terminiate");
            break;

        case RETURN:
            setReturnType(VC_EVT_RET_CANCEL);
            retValue = TerminateExecution;
            break;

		case VC_EVT_RET_CLEAR:
		{
			presentation::TextInputView *textView = dynamic_cast<presentation::TextInputView*> (getActiveView());
			if(textView)
			{
				textView->handleSingleCharClear();
				scheduleRefreshView();
			}

			break;
		}

        default:
        {
            DBGF_TRACE("handleUIEvent unexpected retcode. refreshing...");
            scheduleRefreshView();
        }
    }
    return retValue;
}

void HostIPConfigViewController::startTimers()
{
  //  IdleEngine::getInstance()->addTimer(mainTimeoutTimerId, timeoutSec * 1000, this) ;
}

int HostIPConfigViewController::handleTimerEvent(long timerHandle)
{
    DBGF_TRACE("handleTimerEvent: empty handler for %ld timer", timerHandle);
    return ContinueExecution ;
}

void HostIPConfigViewController::initIPType()
{
	presentation::ButtonListView *limitedView = new presentation::ButtonListView(IPTypeViewId);
	limitedView->SetTimeoutInMillisecs(-1);
	addView(limitedView->getID(), limitedView);

	limitedView->setTitle(title);
	limitedView->setHeader(tr(UI_STR_SELECT_HOST_ADDRESS_TYPE));

	//limitedView->setStyle(generic::LIMITED_LIST_STYLE);
	limitedView->setBackRetcode(CLEAR);
	limitedView->setCancelRetcode(RETURN);

	generic::Button b1(tr(UI_STR_IP_ADDRESS), IP_TYPE_IP);
	limitedView->addButton(b1);

	addNavigation(limitedView->getID(), IP_TYPE_IP, IPViewId);


   /* generic::ButtonsView *view = new generic::ButtonsView(IPTypeViewId);
	view->SetTimeoutInMillisecs(-1);
    addView(view->getID(), view);

    view->setTitle(title);
    view->setHeader(tr(UI_STR_SELECT_HOST_ADDRESS_TYPE));

    view->setStyle(generic::LIMITED_LIST_STYLE);
    view->setBackRetcode(CLEAR);
    view->setCancelRetcode(RETURN);


    generic::Button b1(tr(UI_STR_IP_ADDRESS), IP_TYPE_IP);
    view->addButton(b1);


    addNavigation(view->getID(), IP_TYPE_IP, IPViewId);
    */

}

void HostIPConfigViewController::initIP()
{
    vfigui::uiSetPropertyString(vfigui::UI_PROP_THOUSANDS_SEPARATOR, "");

    presentation::TextInputView *pView = new presentation::TextInputView(IPViewId);

    pView->setTitle(title);
    pView->setHeader(tr(UI_STR_ENTER_HOST_IP));

    pView->setClearButtonRetcode(VC_EVT_RET_CLEAR);
    pView->setCancelButtonRetcode(RETURN);
    pView->setPositiveButtonCaption(tr(UI_STR_NEXT));
    pView->setPositiveButtonRetcode(IP_ENTERED);
    pView->setBackButtonRetcode(CLEAR);

    pView->setInputPrecision(0);
    pView->setMaxSize(127);

    pView->setPlaceholder(generic::placeholderIP);

	addView(pView->getID(), pView);
	std::string hostURL = AppComponents::getInstance()->getNetworkProfile()->GetHostURL(primaryMedia.c_str());
	pView->setDataStr(hostURL);
}

void HostIPConfigViewController::initURL()
{
    vfigui::uiSetPropertyString(vfigui::UI_PROP_THOUSANDS_SEPARATOR, "");
    presentation::TextInputView *pView = new presentation::TextInputView(URLViewId);

	pView->SetTimeoutInMillisecs(-1);
    pView->setTitle(title);
    pView->setHeader(tr(UI_STR_ENTER_HOST_URL));

    pView->setClearButtonRetcode(VC_EVT_RET_CLEAR);
    pView->setCancelButtonRetcode(RETURN);
    pView->setPositiveButtonCaption(tr(UI_STR_NEXT));
    pView->setPositiveButtonRetcode(URL_ENTERED);
    pView->setBackButtonRetcode(CLEAR);

    pView->setInputPrecision(0);
    pView->setMaxSize(127);

    addView(pView->getID(), pView);

    std::string hostURL = AppComponents::getInstance()->getNetworkProfile()->GetHostURL(primaryMedia.c_str());
    pView->setDataStr(hostURL);
}

void HostIPConfigViewController::initPort()
{
    vfigui::uiSetPropertyString(vfigui::UI_PROP_THOUSANDS_SEPARATOR, "");

    presentation::TextInputView *pView = new presentation::TextInputView(PortViewId);

	pView->SetTimeoutInMillisecs(-1);
    pView->setTitle(title);
    pView->setHeader(tr(UI_STR_ENTER_HOST_PORT));

    pView->setClearButtonRetcode(VC_EVT_RET_CLEAR);
    pView->setCancelButtonRetcode(RETURN);
    pView->setPositiveButtonCaption(tr(UI_STR_NEXT));
    pView->setPositiveButtonRetcode(PORT_ENTERED);
    pView->setBackButtonRetcode(CLEAR);

    pView->setInputPrecision(0);
    pView->setMaxSize(5);
    pView->setInputDataType(presentation::INPUT_NUMBERS);
    pView->setPlaceholder(generic::placeholderPort);
    addView(pView->getID(), pView);

	std::string hostPort = AppComponents::getInstance()->getNetworkProfile()->GetHostPort();
    pView->setDataStr(hostPort);
}

void HostIPConfigViewController::initUseSSL()
{
	presentation::ButtonListView *limitedView = new presentation::ButtonListView(UseSSLViewId);

	limitedView->SetTimeoutInMillisecs(-1);

	addView(limitedView->getID(), limitedView);

	limitedView->setTitle(title);
	limitedView->setHeader(tr(UI_STR_USE_SSL));

	//limitedView->setStyle(generic::LIMITED_LIST_STYLE);
	limitedView->setBackRetcode(RETURN);
	limitedView->setCancelRetcode(RETURN);

	//generic::Button b1(tr(UI_STR_OPTION_YES), USE_SSL_YES);
	generic::Button b1("Use SSL", USE_SSL_YES);
	limitedView->addButton(b1);
	//generic::Button b2(tr(UI_STR_OPTION_NO), USE_SSL_NO);
	generic::Button b2("Do Not Use SSL", USE_SSL_NO);
	limitedView->addButton(b2);

    /*generic::ButtonsView *view = new generic::ButtonsView(UseSSLViewId);
	view->SetTimeoutInMillisecs(-1);

    addView(view->getID(), view);

    view->setTitle(title);
    view->setHeader(tr(UI_STR_USE_SSL));

    view->setStyle(generic::LIMITED_LIST_STYLE);
    view->setBackRetcode(RETURN);
    view->setCancelRetcode(RETURN);

    generic::Button b1(tr(UI_STR_OPTION_YES), USE_SSL_YES);
    view->addButton(b1);
    generic::Button b2(tr(UI_STR_OPTION_NO), USE_SSL_NO);
    view->addButton(b2);
    */
}

std::string HostIPConfigViewController::getDataFromView()
{
    std::string dataStr = "";
    BaseView *view = getActiveView() ;

    DBGF_TRACE("The view id = %s", view->getID().c_str());

    if (typeid(*view) == typeid(presentation::TextInputView))
    {
    	presentation::TextInputView *dataView = dynamic_cast<presentation::TextInputView*> (view);
        if(dataView)
            dataStr = dataView->getDataStr();
    }

    return dataStr;
}

void HostIPConfigViewController::setTitle(std::string title)
{
    this->title = title;
}
