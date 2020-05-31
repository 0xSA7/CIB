/*
 * StatusVC.cpp
 *
 *  Created on: Jun 20, 2014
 *      Author: gssdev
 */

#include "StatusVC.h"
#include <log/liblog.h>
#include <html/gui_error.h>
#include "Framework\Core\Utilities\string_utils.h"
#include "Framework\Core\PlatformSpecific\PlatformDependencyOwner.h"
#include <html/gui.h>
#include "Framework\Presentation\Views\SplashView.h"
#include <memory>
namespace generic
{

static std::unique_ptr<StatusVC> mStatusVC;
StatusVC::StatusVC() :
    BViewController(view_controller::vcIDStatusVC)
{
    init();
}

void StatusVC::init()
{
    view = new StatusView();
    view->setBackRetcode(VC_EVT_RET_BACK_BUTTON);
    view->setCancelRetcode(VC_EVT_RET_CANCEL);
    view->setEnterRetcode(VC_EVT_RET_VALUE);
    view->SetTimeoutInMillisecs(-1);
    addView("main", view);
    setActiveViewByName("main");
}

StatusVC::~StatusVC()
{
}

void StatusVC::executeAsMessage()
{
	if (currentLayout != vcLayout)
	{
		DBGF_TRACE("The layout needs to be switched. current %s, needed %s", currentLayout.c_str(), vcLayout.c_str());
		vfigui::uiLayout(vcLayout.c_str());
		currentLayout = vcLayout;
	}
	BaseView::redrawOnRender(true);
    view->show();
    BaseView::redrawOnRender(false);
}

int StatusVC::handleUIEvent(int retcode)
{
    DBGF_TRACE("handleUIEvent: handling retcode %d", retcode);
    switch (retcode)
    {
    // System values
    case VC_EVT_RET_WAIT_TIMEOUT:
        DBGF_TRACE("handleUIEvent: skip this event")
        ;
        break;
    case VC_EVT_RET_TIMEOUT:
    {
        setReturnType(VC_EVT_RET_TIMEOUT);
        return TerminateExecution;
    }
    case VC_EVT_RET_BACK_BUTTON:
        setReturnType(VC_EVT_RET_BACK_BUTTON);
        return TerminateExecution;
    case VC_EVT_RET_CANCEL:
        setReturnType(VC_EVT_RET_CANCEL);
        return TerminateExecution;
    case VC_EVT_RET_VALUE:
        DBGF_TRACE("handleUIEvent: enter has been pressed");
        scheduleRefreshView();
    default:
    {
        DBGF_TRACE("handleUIEvent: the return value is unexpected");
        scheduleRefreshView();
    }
        break;
    }
    return ContinueExecution;
}

int StatusVC::handleTimerEvent(long timerHandle)
{
    DBGF_TRACE("handleTimerEvent: empty handler for %ld timer", timerHandle);
    return ContinueExecution ;
}

// View settings
void StatusVC::setStyle(StatusViewStyle style)
{
    view->setStyle(style);
}

void StatusVC::setFacing(FacingType facing)
{
    view->setFacing(facing);
}

void StatusVC::setTitle(std::string title)
{
    view->setTitle(title);
}

void StatusVC::setHeader(std::string header)
{
    view->setHeader(header);
}

void StatusVC::setMessage(std::string message)
{
    view->setMessage(message);
}

void StatusVC::setIconType(IconType iconType)
{
    view->setIconType(iconType);
}

void StatusVC::setProgress(int progress)
{
    view->setProgress(progress);
}

void StatusVC::setSwipeVisibility(bool showSwipe)
{
    view->setSwipeVisibility(showSwipe);
}

void StatusVC::setTapVisibility(bool showTap)
{
    view->setTapVisibility(showTap);
}

void StatusVC::setInsertVisibility(bool showInsert)
{
    view->setInsertVisibility(showInsert);
}

void StatusVC::displayWaitingStatus(const std::string &title,
                                    const std::string &header,
                                    const std::string &message)
{
//    StatusVC statusMsg;
//    statusMsg.setStyle(WAIT_STYLE);
//    statusMsg.setTitle(title);
//    statusMsg.setHeader(header);
//    statusMsg.setMessage(message);
//    statusMsg.executeAsMessage();
	mStatusVC= std::unique_ptr<StatusVC>(new StatusVC());
	mStatusVC->setStyle(WAIT_STYLE);
	mStatusVC->setTitle(title);
	mStatusVC->setHeader(header);
	mStatusVC->setMessage(message);
	mStatusVC->executeAsMessage();
}

void StatusVC::displayAlertStatus(const std::string &header, const std::string &message, IconType icon,StatusViewStyle aStyle)
{
//    StatusVC statusMsg;
//    statusMsg.setStyle(ALERT_STYLE);
//    statusMsg.setHeader(header);
//    statusMsg.setMessage(message);
//    statusMsg.setIconType(icon);
//    statusMsg.executeAsMessage();
	mStatusVC= std::unique_ptr<StatusVC>(new StatusVC());
	mStatusVC->setStyle(/*ALERT_STYLE*/aStyle);
	mStatusVC->setHeader(header);
	mStatusVC->setMessage(message);
	mStatusVC->setIconType(icon);
	mStatusVC->executeAsMessage();
}

void StatusVC::displaySplashScreen(const std::string &header,int progress)
{
    DBGF_TRACE("displaySplashScreen Splash Screen");
    presentation::SplashView splashView;
    splashView.setHeader(header);
    splashView.setProgress(progress);
    splashView.show();
}
void StatusVC::displayWaitingCardRemoval(const std::string &title,
                                    const std::string &header,
                                    const std::string &message)
{
	std::unique_ptr<StatusVC> lStatusVC(new StatusVC());
	mStatusVC= std::move(lStatusVC);
	//mStatusVC->setStyle(REMOVECARD_STYLE);
	mStatusVC->setTitle(title);
	mStatusVC->setHeader(header);
	mStatusVC->setMessage(message);
	mStatusVC->executeAsMessage();
}
}
