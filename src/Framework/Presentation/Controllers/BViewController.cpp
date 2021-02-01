//to be removed
#ifdef _VRXEVO
#include <svc_net.h>
#endif
#include <log/liblog.h>
#include <html/gui.h>
#include <com/libcom.h>
#include <sysinfo/sysbar.h>
#include "Framework\Core\PlatformSpecific\EventNames.h"
#include "Framework\Core\Utilities\string_utils.h"
#include "BViewController.h"
#include "Framework\Core\Events\BaseEvents.h"
#include "StatusVC.h"
#include "AlertMessageViewController.h"

#include "Framework\Core\PlatformSpecific\PlatformDependencyOwner.h"

generic::FacingType BViewController::_facingType = generic::MERCHANT_FACING;

std::string BViewController::currentLayout = bviewControllerNS::mainLayout;

int BViewController::idleTerminalTimeout=15;
long BViewController::m_iWaitEventTimeout = EVT_INFINITE_WAIT;	//Alhassan_210121

BViewController::BViewController(view_controller::VCID id) { //:app_controller::ApplicationContext(app_controller::ApplicationContextOwner::getApplicationContext()) {
    _id = id;

    this->returnType = VC_EVT_RET_INVALID;
    activeView = NULL ;
    backBttnName = "";
    eventMask = EVENT_USER | EVENT_TIMER;
    returnType = VC_EVT_RET_INVALID;

    needToShowView = needToRefreshView = true;

    init();

}

BViewController::~BViewController() {
    std::map<std::string, BaseView *>::iterator it ;
    for (it=managedViews.begin(); it!=managedViews.end(); ++it) {
        BaseView *v = (BaseView *)it->second ;//TODO HSHM this is not thread safe because this pointer is used in callback function as well, -> need to be thread safe
        if (v!=NULL) {
// canceling will terminate displaying background views like wait or splash
			v->cancel();//HSHM uncomment to prevent callback events when possible as the view pointer is shared with the callback thread
			delete v;
		}
	}
}

int BViewController::setTimer(std::string timerName, double timeoutInMillisecs) {
    return 0;
}

int BViewController::cancelNamedTimer(std::string timerName) {
    return 0;
}

int BViewController::cancelAllTimers() {
    return 0;
}

void BViewController::addView(std::string name, BaseView *view) {
    // don't add invalid view
    if (name.empty() || view==NULL)
        return ;
    managedViews[name] = view ;
}

void BViewController::addView(BaseView *view) {
    // don't add invalid view
    if (view==NULL)
        return ;
    addView(view->getID(), view);
}


void BViewController::init() {
    eventMask = EVENT_USER | EVENT_TIMER;
    returnType = VC_EVT_RET_INVALID;
    setVCLayout(bviewControllerNS::mainLayout);
}

void BViewController::preExecute() {
    vfigui::uiSetPropertyInt(vfigui::UI_PROP_UPDATE_EVENTS, 0);
	DBGF_TRACE("BViewController::preExecute()");
}

void BViewController::postExecute() {
	DBGF_TRACE("BViewController::postExecute()");
}

void BViewController::execute() {
    DBGF_TRACE("BVC enter execute VC: %d", _id);

    needToShowView = true ;
    needToRefreshView = true ;
    startTimers() ;
    // display the currently active view
    preExecute();

    while (activeView != NULL) {
        if (currentLayout != vcLayout) {
            DBGF_TRACE("The layout needs to be switched. current %s, needed %s", currentLayout.c_str(), vcLayout.c_str());
            vfigui::uiLayout(vcLayout.c_str());
            currentLayout = vcLayout;
        }

        // this has to be before display. ui settings wont get any effect after.
        beforeWaitEvent();
        if (needToShowView || needToRefreshView) {
			displayView();

			needToShowView = false;
            needToRefreshView = false;
        }

        events::EventData eventData = {NULL};
        int returnedEventMask = getEvent(eventData);
        afterWaitEvent();

        if (returnedEventMask & EVENT_USER) {
            DBGF_TRACE("execute: got a EVENT_USER with regionId %d VC: %d", eventData.uiRegionId, _id);
            int retCode = getActiveViewRetcode(eventData.uiRegionId);
            if (handleUIEvent(retCode) == TerminateExecution) {
				break;
			}
        }

        if (returnedEventMask & EVENT_KBD) {

			int keyCode = getActiveViewRetcode(0);
			DBGF_TRACE("execute: EVENT_KBD %d kCode: %d", (int)_id, keyCode);

			if (handleKeyboardEvent(keyCode) == TerminateExecution) {
				break;
            }
		}

		if (returnedEventMask & EVENT_CARD) {
            DBGF_TRACE("execute: EVENT_CARD");
            if (handleCardEvent() == TerminateExecution) {
                break;
            }
        }

        if (returnedEventMask & EVENT_ICC1_REM) {
            DBGF_TRACE("execute: EVENT_ICC1_REM");
            if (handleCardRemovalEvent() == TerminateExecution) {
                break;
            }
        }

        if (returnedEventMask & EVENT_TIMER) {
            // handle timer event.
            DBGF_TRACE("execute: EVENT_TIMER %d", (int)_id);
			
            if (handleTimerEvent(eventData.raisedHandle) == TerminateExecution) {
                break;
            }
        }

        if (returnedEventMask & EVENT_COM1) {
            // handle COM1 event.
            DBGF_TRACE("execute: EVENT_COM1 %d", (int)_id);

            if (handleCOM1Event() == TerminateExecution) {
                break;
            }
        }

        if (returnedEventMask & EVENT_NETWORK) {
            // handle network signal event.
            DBGF_TRACE("execute: EVENT_NETWORK for signal");
            if (handleNetworkUpEvent() == TerminateExecution) {
                break;
            }
        }

//        if (returnedEventMask & EVENT_TMS)
//        {
//        	DBGF_TRACE("execute: EVENT_TMS");
//        	int tmsEventId = 0;
//
//        	ApplicationContext* pAppContext = app_controller::ApplicationContextOwner::getApplicationContext();
//			ITmsAgent* pTmsAgent = pAppContext->getTmsAgentCommunicator();
//			if( pTmsAgent )
//			{
//				tmsEventId = (int) pTmsAgent->GetTmsEventStatus();
//				if (handleTMSEvent(tmsEventId) == TerminateExecution)
//				{
//					break;
//				}
//			}
//        }

        if (returnedEventMask & EVENT_CTLS)
        {
            LOGF_TRACE("execute: EVENT_CTLS");
            if(handleCtlsEvent(eventData.raisedHandle) == TerminateExecution)
                break;

        }

        // forward events to subclass
        if (handleMiscEvent(returnedEventMask) == TerminateExecution)
		{
			break;
		}
	}
    postExecute();
    DBGF_TRACE("BVC execute end VC %d", _id);
}


BaseView *BViewController::getView(std::string viewId)
{
    if (viewId.empty())
        return NULL ;

    if (managedViews.find(viewId) != managedViews.end())
    {
        return managedViews[viewId] ;
    }

    return NULL;
}

void BViewController::setActiveView(BaseView *view)
{
    if (view==NULL)
        return ;

    if (activeView==NULL || (view->getID() != activeView->getID()) )
    {
        activeView=view ;
        needToShowView = true ;
        return ;
    }
    // else nothing to do
    DBGF_TRACE("BVC::setActiveView both view are the same, no change");
}

void BViewController::setActiveViewByName(std::string name)
{
	DBGF_TRACE("BVC::setting ActiveView\'%s\'", name.c_str());

	BaseView *view = getView(name) ;
	if (view != NULL)
	{
		setActiveView(view) ;
	}
	else
	{
		DBGF_TRACE("view not found");
	}
}

BaseView *BViewController::getActiveView()
{
    // \TODO LBR  should check actiview not null or throw exception
    return activeView;
}

void BViewController::scheduleNextPageView()
{
    if (activeView == 0)
    {
        return;
    }

    // Adjust the view list to next page
    activeView->switchToNextPage();

    scheduleRefreshView();
}

void BViewController::schedulePrevPageView()
{
    if (activeView == 0)
    {
        return;
    }

    // Adjust the view list to next page
    activeView->switchToPrevPage();

    scheduleRefreshView();
}

int BViewController::getActiveViewRetcode(int regionId)
{
	BaseView *view = activeView;
	if (view != NULL)
	{
	    DBGF_TRACE("getting retcode form view %s", view->getID().c_str());
		return view->getReturnValue(0);
	}
	return -1;
}

ViewReturnCode BViewController::getReturnType() const
{
    return returnType;
}

void BViewController::setReturnType(ViewReturnCode returnType)
{
    this->returnType = returnType;
}


int BViewController::handleUIEvent(int retcode)
{
    DBGF_TRACE("handleUIEvent: empty handler for retcode %d", retcode);
    return ContinueExecution;
}

int BViewController::handleKeyboardEvent(int keycode)
{
	DBGF_TRACE("handleKeyboardEvent: empty handler for keycode %d", keycode);
	return ContinueExecution;
}

int BViewController::handleCardEvent()
{
	DBGF_TRACE("BViewController::handleCardEvent()");
    return ContinueExecution;
}

int BViewController::handleTMSEvent(int eventId)
{
	DBGF_TRACE("BViewController::handleTMSEvent(), eventId = %d", eventId);
    return ContinueExecution;
}

int BViewController::handleCardRemovalEvent()
{
    DBGF_TRACE("BViewController::handleCardRemovalEvent()");
    return ContinueExecution;
}

int BViewController::handleNetworkUpEvent()
{
    return ContinueExecution;
}

int BViewController::handleTimerEvent(long timerHandle)
{
	DBGF_TRACE("handleTimerEvent: empty handler for %ld timer", timerHandle);

    return ContinueExecution ;
}

int BViewController::handleCOM1Event()
{
	DBGF_TRACE("BViewController::handleCOM1Event()");
    return ContinueExecution ;
}


int BViewController::handleCtlsEvent(long ledState)
{
    DBGF_TRACE("handleCtlsEvent: ledState %ld ", ledState);
    return ContinueExecution ;
}

int BViewController::handleMiscEvent(int eventMask)
{
    DBGF_TRACE("handleMiscEvent: empty handler for retcode %d", eventMask);
    return ContinueExecution ;
}

// ------------------ Private members ----------------

void BViewController::refreshActiveView()
{
    BaseView *view = activeView ;
    if (view != NULL)
    {
        view->refresh() ;
        needToRefreshView = false ;
    }
}

void BViewController::showActiveView()
{
	BaseView *view = activeView ;
    if (view != NULL)
    {
        view->show() ;
        needToShowView = false ;
    }
}
//Alhassan_210121
void BViewController::setWaitEventTimeout(int timeout)
{
	m_iWaitEventTimeout = timeout;
}

int BViewController::getEvent(events::EventData& eventData)
{
	return BaseEvents::getInstance()->waitForEvents(m_iWaitEventTimeout,eventData);	//Alhassan_210121
}

void BViewController::handleEvent(int event)
{
    return;
}

void BViewController::enableBackBttn()
{
    BaseView *view = activeView;
    if (view && backBttnName.length() > 0)
    {
        view->setHtmlVariables(backBttnName, utility::inttostr(VC_EVT_RET_BACK_BUTTON));
    }
}

void BViewController::setFacingType(generic::FacingType facingType)
{
    _facingType = facingType;
    BaseView::setGlobalFacing(facingType);
}

generic::FacingType BViewController::getFacingType()
{
    return _facingType;
}

void BViewController::setBackButtonStatus(generic::ButtonStatus status)
{
    BaseView *view = getActiveView();
    if (view != NULL)
    {
        view->setBackButtonStatus(status);
    }
}

void BViewController::displayView()
{
    showActiveView();
}

void BViewController::setVCLayout(const std::string layout)
{
    this->vcLayout = layout;
}

void BViewController::setIdleTerminalTimeout(int timeout)
{
	idleTerminalTimeout=timeout;
    DBGF_TRACE("setting idle terminal timeout %d ", idleTerminalTimeout);
}

int  BViewController::getIdleTerminalTimeout()
{
	return idleTerminalTimeout;
}
