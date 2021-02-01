/*
 *  BaseEvents.cpp
 *
 *  Created on: June 18, 2014
 *  Author: John Gummadi
 */

#include <log/liblog.h>
#include <svc.h>
#include "Framework\Core\PlatformSpecific\EventNames.h"
#include <assert.h>
#include <string.h>
#include "BaseEvents.h"
#include "Framework\Core\PlatformSpecific\PlatformDependencyOwner.h"

BaseEvents* BaseEvents::s_pInstance = NULL;
pthread_mutex_t BaseEvents::s_instanceMutex = PTHREAD_MUTEX_INITIALIZER;

BaseEvents* BaseEvents::getInstance()
{
    pthread_mutex_lock(&s_instanceMutex);
    if (! s_pInstance)
    {
        s_pInstance = new BaseEvents();
    }
    pthread_mutex_unlock(&s_instanceMutex);
    return s_pInstance;
}

BaseEvents::BaseEvents():
        kRefAppId(1),
        kEventCapacity(10),
        kEventsCount(5),


		kEventUserIndex(0), kEventUser(1000),
		kEventUSBIndex(1), kEventUSB(1001),
		kEventCardIndex(2), kEventCard(1002),
		kEventTimerIndex(3), kEventTimer(OS_EVT_TIMER),
		kEventCOM1Index(4),kEventCOM1(OS_EVT_COM1),
		//Not Used
		kEventTMSIndex(5), kEventTMS(1003),
		kEventCardRemovalIndex(6), kEventCardRemoval(1004),
		kEventKeyboardIndex(7), kEventKeyboard(OS_EVT_KBD),
		kEventCtlsIndex(8), kEventCtls(1005),
		kEventNetworkUpIndex(9), kEventNetworkUp(1006)
{

	pthread_mutex_init(&mEventLock, NULL);
    createEventTypes();
    mEventInitialed = evt_init(SIDE_BOTH, kRefAppId, kEventCapacity);
}

BaseEvents::~BaseEvents()
{
    evt_destroy();
    deleteEventTypes();
    pthread_mutex_destroy(&mEventLock);
}

long BaseEvents::startTimer(unsigned long timeout)
{
    DBGF_TRACE("BaseEvents::startTimer seting up a timer for %d ms", timeout);
    return evt_start_timer(timeout);
}

void BaseEvents::stopTimer(long handle)
{
    DBGF_TRACE("BaseEvents::startTimer canceling a timer with handle %d", handle);
    evt_stop_timer(handle);
}

/* NOTE: Right now events are hard-coded in BaseEvents. Depending on t=our needs,
 * we can allow the caller to set what events the it is interested in.
 */
void BaseEvents::createEventTypes()
{
	pthread_mutex_lock(&mEventLock);

    mpEvents = new Event[kEventsCount];
    initEvent(&mpEvents[kEventUserIndex], evt_make_uid(kRefAppId, kEventUser), 0);
    initEvent(&mpEvents[kEventUSBIndex], evt_make_uid(kRefAppId, kEventUSB), 0);
    initEvent(&mpEvents[kEventCardIndex], evt_make_uid(kRefAppId, kEventCard), 0);
    initEvent(&mpEvents[kEventTimerIndex], evt_make_uid_os(kRefAppId, kEventTimer), EVT_ANY_HANDLE);
    initEvent(&mpEvents[kEventCOM1Index],evt_make_uid_os(kRefAppId,kEventCOM1),0);

//    initEvent(&mpEvents[kEventTMSIndex], evt_make_uid(kRefAppId, kEventTMS), 0);
//    initEvent(&mpEvents[kEventCardRemovalIndex],evt_make_uid(kRefAppId, kEventCardRemoval), 0);
//    initEvent(&mpEvents[kEventKeyboardIndex], evt_make_uid_os(kRefAppId, kEventKeyboard), 0);
//    initEvent(&mpEvents[kEventCtlsIndex], evt_make_uid(kRefAppId, kEventCtls), 0);
//    initEvent(&mpEvents[kEventNetworkUpIndex], evt_make_uid(kRefAppId, kEventNetworkUp), 0);

    pthread_mutex_unlock(&mEventLock);
}

void BaseEvents::initCom1Handle()
{
	pthread_mutex_lock(&mEventLock);

    initEvent(&mpEvents[kEventCOM1Index],evt_make_uid_os(kRefAppId,kEventCOM1),0);

    pthread_mutex_unlock(&mEventLock);
}
void BaseEvents::initEvent(Event* pEvent, UID eventId, long handle)
{
    assert(pEvent!=NULL);
    pEvent->id = eventId;
    pEvent->handle = handle;
    memset(pEvent->raised_data, 0, sizeof(pEvent->raised_data));
    pEvent->raised_flag = 0;
    pEvent->raised_timestamp = 0;
    pEvent->raised_version = 0;
}

void BaseEvents::deleteEventTypes()
{
	pthread_mutex_lock(&mEventLock);
    if (mpEvents!=NULL)
    {
        delete [] mpEvents;
        mpEvents = NULL;
    }
    pthread_mutex_unlock(&mEventLock);
}

// Waits infinitely until some event occurs
int BaseEvents::waitForEvents(events::EventData& eventData)
{
    return waitForEvents(EVT_INFINITE_WAIT, eventData);
}


/*
 * The execute() function calls this, and this is a blocking call.
 */
int BaseEvents::waitForEvents(int timeout, events::EventData& eventData)
{
    memset(&eventData, 0, sizeof(events::EventData));

    /*
     * Here we need to check if we have pending ui events that we did not process
     */

    // lock the list access
    pthread_mutex_lock(&mEventLock);
    if (!uiPendingEventsQueue.empty())
    {

        DBGF_TRACE("waitForEvents: pending ui events %d", uiPendingEventsQueue.size());
        events::UIEventData uiEventData = uiPendingEventsQueue.front();
        // dont forget to remove the front item out of the queue;
        uiPendingEventsQueue.pop_front();

        DBGF_TRACE("waitForEvents: pending ui event is for region %d", uiEventData.uiRegionId);

        // make the event mask
        eventData.eventMask |= EVENT_USER;
        eventData.uiRegionId = uiEventData.uiRegionId;

        // before returning we need to unlock the mutex
        pthread_mutex_unlock(&mEventLock);
        return eventData.eventMask;
    }
    pthread_mutex_unlock(&mEventLock);


#if (1)
    /*
     * This seems to be causing thread leak in ADK
     */
    //WaiterHandle handle = evt_init_waiter_group(mpEvents, kEventsCount, timeout, WAIT_ANY);
    //int ret = evt_wait_handle(handle);

    /*
     * This is new API in ADK 1.6
     */
    uint32_t evtCount = (uint32_t)kEventsCount;
    WaiterHandle waiter = evt_init_waiter(mpEvents, evtCount);
    int ret = evt_wait_by_handle(waiter, timeout, WAIT_ANY);	//Alhassan_210121

    if (ret == 0) {
        ret = evt_get_by_handle(waiter, mpEvents, evtCount);
	}
    if(waiter)//HSHM should destroy the waiter so the waiting thread is terminated otherwise it causes thread leak and at some point the the application wouldn't be able to start new threads to wait for events
    {
    	int destroyres=evt_destroy_waiter(waiter);

        DBGF_TRACE("evt_destroy_waiter result: %d", destroyres);
    }
#else
    int ret = evt_wait_group(mpEvents, kEventsCount, timeout, WAIT_ANY);
#endif

    if (ret > 0)
    {
    	// We need to lock it here as we don't want the signal..() functions to change mpEvents before this function changes the raised_flag.
    	pthread_mutex_lock(&mEventLock);

        if (mpEvents[kEventUserIndex].raised_flag)
        {
            //eventData.raisedHandle = mpEvents[kEventUserIndex].raised_handle;
            /*
            int regionId = 0;
            memcpy(&regionId, mpEvents[kEventUserIndex].raised_data, sizeof(int));
            eventData.uiRegionId = regionId;
            */

            DBGF_TRACE("waitForEvents pending ui events %d", uiPendingEventsQueue.size());
            if (uiPendingEventsQueue.size() > 0)
            {
                eventData.eventMask |= EVENT_USER;
                events::UIEventData uiEventData = uiPendingEventsQueue.front();
                uiPendingEventsQueue.pop_front();
                eventData.uiRegionId = uiEventData.uiRegionId;
            }
            mpEvents[kEventUserIndex].raised_flag = 0;
        }

        if (mpEvents[kEventUSBIndex].raised_flag)
        {
            DBGF_TRACE("BaseEvents::waitForEvents - EVENT_USB signaled");
            eventData.eventMask |= EVENT_USB;
            //eventData.raisedHandle = mpEvents[kEventUSBIndex].raised_handle;
            mpEvents[kEventUSBIndex].raised_flag = 0;
        }

        if (mpEvents[kEventTimerIndex].raised_flag)
        {
            DBGF_TRACE("BaseEvents::waitForEvents - EVENT_TIMER signaled. handle %d", mpEvents[kEventTimerIndex].raised_handle);
            eventData.eventMask |= EVENT_TIMER;
            eventData.raisedHandle = mpEvents[kEventTimerIndex].raised_handle;
            mpEvents[kEventTimerIndex].raised_flag = 0;
        }

        if (mpEvents[kEventCardIndex].raised_flag)
        {
            DBGF_TRACE("BaseEvents::waitForEvents - EVENT_CARD (Card) signaled");
            eventData.eventMask |= EVENT_CARD;
            //eventData.raisedHandle = mpEvents[kEventCardIndex].raised_handle;
            mpEvents[kEventCardIndex].raised_flag = 0;
        }

        if (mpEvents[kEventCOM1Index].raised_flag)
        {
            DBGF_TRACE("BaseEvents::waitForEvents - EVENT_COM1 signaled. handle %d", mpEvents[kEventCOM1Index].raised_handle);
            eventData.eventMask |= EVENT_COM1;
            eventData.raisedHandle = mpEvents[kEventCOM1Index].raised_handle;
            mpEvents[kEventCOM1Index].raised_flag = 0;
        }

//        if (mpEvents[kEventTMSIndex].raised_flag)
//        {
//            DBGF_TRACE("BaseEvents::waitForEvents - EVENT_TMS signaled");
//            eventData.eventMask |= EVENT_TMS;
//            //eventData.raisedHandle = mpEvents[kEventTMSIndex].raised_handle;
//            mpEvents[kEventTMSIndex].raised_flag = 0;
//        }
//
//
//        if (mpEvents[kEventCardRemovalIndex].raised_flag)
//        {
//            DBGF_TRACE("BaseEvents::waitForEvents - EVENT_ICC1_REM signaled");
//            eventData.eventMask |= EVENT_ICC1_REM;
//            //eventData.raisedHandle = mpEvents[kEventCardRemovalIndex].raised_handle;
//            mpEvents[kEventCardRemovalIndex].raised_flag = 0;
//        }
//
//        if (mpEvents[kEventKeyboardIndex].raised_flag)
//		{
//			DBGF_TRACE("BaseEvents::waitForEvents - EVENT_KBD signaled");
//			eventData.eventMask |= EVENT_KBD;
//			//eventData.raisedHandle = mpEvents[kEventKeyboardIndex].raised_handle;
//			mpEvents[kEventKeyboardIndex].raised_flag = 0;
//		}
//
//        if (mpEvents[kEventCtlsIndex].raised_flag)
//        {
//            DBGF_TRACE("BaseEvents::waitForEvents - EVENT_CTLS_LED signaled");
//            eventData.eventMask |= EVENT_CTLS;
//            eventData.raisedHandle = mpEvents[kEventCtlsIndex].raised_handle;
//            mpEvents[kEventCtlsIndex].raised_flag = 0;
//        }
//
//        if (mpEvents[kEventNetworkUpIndex].raised_flag)
//        {
//            DBGF_TRACE("BaseEvents::waitForEvents - Network signal [EVENT_NETWORK] signaled");
//            eventData.eventMask |= EVENT_NETWORK;
//            mpEvents[kEventNetworkUpIndex].raised_flag = 0;
//        }
        pthread_mutex_unlock(&mEventLock);

    }

    DBGF_TRACE("raised event mask %x", eventData.eventMask);
    return eventData.eventMask;
}


// The View raises this UI event.
void BaseEvents::signalUIEvent(int regionId)
{
    pthread_mutex_lock(&mEventLock);

    // put the even in the queue only when the current even is already raised.

    uiPendingEventsQueue.push_back(events::UIEventData(regionId));
    DBGF_TRACE("total on pending %d", uiPendingEventsQueue.size());

    int raised = evt_raise(&mpEvents[kEventUserIndex]);
    pthread_mutex_unlock(&mEventLock);
}

// The System (?) raises this USB event.
void BaseEvents::signalUSBEvent()
{
//    DBGF_TRACE("BaseEvents::signalUSBEvent");
//    pthread_mutex_lock(&mEventLock);
//    int raised = evt_raise(&mpEvents[kEventUSBIndex]);
//    pthread_mutex_unlock(&mEventLock);
}

// The PresentCardMonitor signals this Card event.
void BaseEvents::signalCardEvent()
{
    DBGF_TRACE("BaseEvents::signalCardEvent");
    pthread_mutex_lock(&mEventLock);
    int raised = evt_raise(&(mpEvents[kEventCardIndex]));
    pthread_mutex_unlock(&mEventLock);
}

void BaseEvents::signalCom1Event()
{
    DBGF_TRACE("BaseEvents::signalCom1Event");
    pthread_mutex_lock(&mEventLock);
    int raised = evt_raise(&(mpEvents[kEventCOM1Index]));
    pthread_mutex_unlock(&mEventLock);
}
void BaseEvents::signalTMSEvent()
{
//    DBGF_TRACE("BaseEvents::signalTMSEvent");
//    pthread_mutex_lock(&mEventLock);
//    int raised = evt_raise(&(mpEvents[kEventTMSIndex]));
//    pthread_mutex_unlock(&mEventLock);
}
// The PresentCardMonitor signals this Card Removal event.
void BaseEvents::signalCardRemovalEvent()
{
//    DBGF_TRACE("BaseEvents::signalCardRemovalEvent");
//    pthread_mutex_lock(&mEventLock);
//    int raised = evt_raise(&(mpEvents[kEventCardRemovalIndex]));
//    pthread_mutex_unlock(&mEventLock);
}

void BaseEvents::signalCtlsEvent(long ledState)
{
    //DBGF_TRACE("BaseEvents::signalCtlsLEDEvent");
//    pthread_mutex_lock(&mEventLock);
//    int raised = evt_raise(&(mpEvents[kEventCtlsIndex]));
//    mpEvents[kEventCtlsIndex].raised_handle = ledState;
//    pthread_mutex_unlock(&mEventLock);
}

void BaseEvents::signalNetworkUpEvent()
{
//    DBGF_TRACE("BaseEvents::signalNetworkUpEvent");
//    pthread_mutex_lock(&mEventLock);
//    int raised = evt_raise(&(mpEvents[kEventNetworkUpIndex]));
//    pthread_mutex_unlock(&mEventLock);
}

void BaseEvents::setCom1Handle(long handle)
{
	pthread_mutex_lock(&mEventLock);

	if(mpEvents)
		mpEvents[kEventCOM1Index].handle = handle;

	pthread_mutex_unlock(&mEventLock);
}

