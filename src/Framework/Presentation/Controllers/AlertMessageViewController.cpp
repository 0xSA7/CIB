/*
 * File: AlertMessageViewController.cpp
 * Creation Date: Mar 14, 2015
 * Author: t_manojg1
 *
 */

#include "AlertMessageViewController.h"

#include <log/liblog.h>
#include <html/gui_error.h>
#include <html/gui.h>
#include "Framework\Presentation\UI\Translation.h"
#include "Framework\Presentation\UI\UIDefines.h"
#include "Framework\Core\Events\BaseEvents.h"
#include <memory>
namespace generic
{

static std::unique_ptr<AlertMessageViewController> mAlertMessageViewController;
//REGISTER_VC2(AlertMessageViewController, view_controller::vcIDAlert)

AlertMessageViewController::AlertMessageViewController() :
    BViewController(view_controller::vcIDAlert)
{
    init();
}

void AlertMessageViewController::init()
{
    //timeoutSec = defTimeoutSec;
    timeoutSec = getIdleTerminalTimeout();
    pressedButton = M_UNDEFINED_ALERT_BUTTON;
    view = new AlertMessageView();
    view->setCancelRetcode(VC_EVT_RET_CANCEL);
    view->setPositiveButtonRetcode(VC_EVT_RET_YES);
    view->setNegativeButtonRetcode(VC_EVT_RET_NO);
    view->setExtraButtonRetcode(VC_EVT_RET_EXTRA_BUTTON);

    addView("main", view);
    setActiveViewByName("main");
}

AlertMessageViewController::~AlertMessageViewController()
{
    // view will be removed by parent
}

void AlertMessageViewController::setTitle(const std::string &title)
{
    view->setTitle(title);
}

void AlertMessageViewController::setHeader(const std::string &header)
{
    view->setHeader(header);
}

void AlertMessageViewController::setMessage(const std::string &message)
{
    view->setMessage(message);
}

void AlertMessageViewController::setTimeout(int timeoutSec)
{
    this->timeoutSec = timeoutSec;
}

void AlertMessageViewController::setIconType(IconType iconType)
{
    view->setIconType(iconType);
}

void AlertMessageViewController::setNegativeButtonCaption(const std::string &caption)
{
    view->setNegativeButtonCaption(caption);
}

void AlertMessageViewController::setPositiveButtonCaption(const std::string &caption)
{
    view->setPositiveButtonCaption(caption);
}

void AlertMessageViewController::setExtraButtonStyle(ButtonStyle style)
{
    view->setExtraButtonStyle(style);
}

void AlertMessageViewController::setExtraButtonCaption(const std::string caption)
{
    view->setExtraButtonCaption(caption);
}

void AlertMessageViewController::displayWarning(const std::string &title,
                               const std::string &message)
{
    displayDetailedWarning(title, tr(UI_STR_ALERT), message);
}

void AlertMessageViewController::displayDetailedWarning(const std::string &title, const std::string &header,
                                  const std::string &message,int warningTimeout)
{
//    AlertMessageViewController warnMsg;
//    warnMsg.setTitle(title);
//    DBGF_TRACE("Warning time out %d",warningTimeout);
//    warnMsg.setTimeout(warningTimeout);
//    warnMsg.setHeader(header);
//    warnMsg.setIconType(EXCLAMATION_ICON);
//    warnMsg.setMessage(message);
//	warnMsg.setExtraButtonCaption(tr(UI_STR_BUTTON_CANCEL));
//	warnMsg.setExtraButtonStyle(NEGATIVE_BUTTON_STYLE);
//    warnMsg.execute();
//
    mAlertMessageViewController= std::unique_ptr<AlertMessageViewController>(new AlertMessageViewController());

    mAlertMessageViewController->setTitle(title);
	DBGF_TRACE("Warning time out %d",warningTimeout);
	mAlertMessageViewController->setTimeout(warningTimeout);
	mAlertMessageViewController->setHeader(header);
	mAlertMessageViewController->setIconType(EXCLAMATION_ICON);
	mAlertMessageViewController->setMessage(message);
	mAlertMessageViewController->setExtraButtonCaption(tr(UI_STR_BUTTON_CANCEL));
	mAlertMessageViewController->setExtraButtonStyle(NEGATIVE_BUTTON_STYLE);
	mAlertMessageViewController->execute();

}

int AlertMessageViewController::displayError(const std::string &title,
                          const std::string &message,int timeout)
{
    return displayDetailedError(title, tr(UI_STR_ERROR), message,timeout);
}

int AlertMessageViewController::displayDetailedError(const std::string &title, const std::string &header,
                                  const std::string &message,int timeout)
{
//    AlertMessageViewController errorMsg;
//    errorMsg.setTimeout(timeout);
//    errorMsg.setTitle(title);
//    errorMsg.setHeader(header);
//    errorMsg.setIconType(CROSS_ICON);
//    errorMsg.setMessage(message);
//    errorMsg.setExtraButtonCaption(tr(UI_STR_BUTTON_CANCEL));
//    errorMsg.setExtraButtonStyle(NEGATIVE_BUTTON_STYLE);
//    errorMsg.execute();

    mAlertMessageViewController= std::unique_ptr<AlertMessageViewController>(new AlertMessageViewController());

	mAlertMessageViewController->setTimeout(timeout);
	mAlertMessageViewController->setTitle(title);
	mAlertMessageViewController->setHeader(header);
	mAlertMessageViewController->setIconType(CROSS_ICON);
	mAlertMessageViewController->setMessage(message);
	mAlertMessageViewController->setExtraButtonCaption(tr(UI_STR_BUTTON_CANCEL));
	mAlertMessageViewController->setExtraButtonStyle(NEGATIVE_BUTTON_STYLE);
	mAlertMessageViewController->execute();
    return 0;
}

void AlertMessageViewController::displayStatus(const std::string &header, const std::string &message)
{
//    AlertMessageViewController statusMsg;
//    statusMsg.setTimeout(2);
//    statusMsg.setHeader(header);
//    statusMsg.setMessage(message);
//    statusMsg.setExtraButtonCaption(tr(UI_STR_BUTTON_OK));
//    statusMsg.setExtraButtonStyle(POSITIVE_BUTTON_STYLE);
//    statusMsg.execute();

    mAlertMessageViewController= std::unique_ptr<AlertMessageViewController>(new AlertMessageViewController());
	mAlertMessageViewController->setTimeout(2);
	mAlertMessageViewController->setHeader(header);
	mAlertMessageViewController->setMessage(message);
	mAlertMessageViewController->setExtraButtonCaption(tr(UI_STR_BUTTON_OK));
	mAlertMessageViewController->setExtraButtonStyle(POSITIVE_BUTTON_STYLE);
	mAlertMessageViewController->execute();
}

void AlertMessageViewController::displayNotification(const std::string &title,
                                  const std::string &message)
{
//    AlertMessageViewController notifMsg;
//    notifMsg.setTimeout(2);
//    notifMsg.setTitle(title);
//    notifMsg.setHeader(tr(UI_STR_SUCCESS));
//    notifMsg.setMessage(message);
//    notifMsg.setIconType(CHECK_ICON);
//    notifMsg.setExtraButtonCaption(tr(UI_STR_BUTTON_OK));
//    notifMsg.setExtraButtonStyle(POSITIVE_BUTTON_STYLE);
//    notifMsg.execute();

    mAlertMessageViewController= std::unique_ptr<AlertMessageViewController>(new AlertMessageViewController());
	mAlertMessageViewController->setTimeout(2);
	mAlertMessageViewController->setTitle(title);
	mAlertMessageViewController->setHeader(tr(UI_STR_SUCCESS));
	mAlertMessageViewController->setMessage(message);
	mAlertMessageViewController->setIconType(CHECK_ICON);
	mAlertMessageViewController->setExtraButtonCaption(tr(UI_STR_BUTTON_OK));
	mAlertMessageViewController->setExtraButtonStyle(POSITIVE_BUTTON_STYLE);
	mAlertMessageViewController->execute();
}

int AlertMessageViewController::handleUIEvent(int retcode)
{
	DBGF_TRACE("AlertMessageViewController:handleUIEvent = [%d]", retcode);

    int returnVal = ContinueExecution;

    switch (retcode)
    {
    // System values
    case VC_EVT_RET_WAIT_TIMEOUT:
        DBGF_TRACE("handleUIEvent skip this event (do nothing)")
        ;
        break;
    case VC_EVT_RET_TIMEOUT:
    {
        setReturnType(VC_EVT_RET_TIMEOUT);
        returnVal = TerminateExecution;
        break;
    }
    case VC_EVT_RET_BACK_BUTTON:
    case VC_EVT_RET_CANCEL:
    {
        DBGF_TRACE("handleUIEvent: Back or Cancel button has been pressed");
        setReturnType(VC_EVT_RET_BACK_BUTTON);
        if (retcode == VC_EVT_RET_CANCEL)
        {
            setReturnType(VC_EVT_RET_CANCEL);
        }
        BaseEvents::getInstance()->stopTimer(mainTimeoutTimerId);
        returnVal = TerminateExecution;
        break;
    }
    case VC_EVT_RET_NEXT_PAGE_BUTTON:
        scheduleNextPageView();
        break;
    case VC_EVT_RET_PREV_PAGE_BUTTON:
        schedulePrevPageView();
        break;
    case VC_EVT_RET_YES:
    {
        DBGF_TRACE("handleUIEvent: Positive button has been pressed");
        setReturnType(VC_EVT_RET_VALUE);
        pressedButton = M_POSITIVE_ALERT_BUTTON;
        BaseEvents::getInstance()->stopTimer(mainTimeoutTimerId);
        returnVal = TerminateExecution;
    }
        break;
    case VC_EVT_RET_NO:
    {
        DBGF_TRACE("handleUIEvent: Negative button has been pressed");
        setReturnType(VC_EVT_RET_VALUE);
        pressedButton = M_NEGATIVE_ALERT_BUTTON;
        BaseEvents::getInstance()->stopTimer(mainTimeoutTimerId);
        returnVal = TerminateExecution;
    }
        break;
    case VC_EVT_RET_EXTRA_BUTTON:
    {
        DBGF_TRACE("handleUIEvent: Extra button has been pressed");
        setReturnType(VC_EVT_RET_VALUE);
        pressedButton = M_EXTRA_ALERT_BUTTON;
        BaseEvents::getInstance()->stopTimer(mainTimeoutTimerId);
        returnVal = TerminateExecution;
    }
        break;
    default:
    {
        DBGF_TRACE("handleUIEvent unexpected retcode. refreshing...");
        scheduleRefreshView();
    }
    }

    return returnVal;
}

int AlertMessageViewController::handleTimerEvent(long timerId)
{
    DBGF_TRACE("received a timer event. handle %ld", timerId);

    BaseEvents::getInstance()->stopTimer(mainTimeoutTimerId);
    return TerminateExecution;

    //return ContinueExecution;
}

void AlertMessageViewController::startTimers()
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
}

