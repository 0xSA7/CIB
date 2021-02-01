/*
 *  BaseEvents.h
 *  This is a singleton, that exposes waitOnEvent() (onEvent what ever we
 *  want to call) and signals the waitEvent variables in onXXEvent().
 *
 *  The View classes (via BaseView) can call signalXXEvent() that will internally
 *  signal the waitOnEvent(). So any ViewController can simply get the instance
 *  of this class (BaseEvents), and call waitOnEvent(), and it will block
 *  until it receives an event (UI or timer, etc.,)
 *
 *  Created on: June 18, 2014
 *  Author: John Gummadi
 */


#ifndef _BASEEVENTS_H_
#define _BASEEVENTS_H_

#include <pthread.h>
#include "evt/libevt.h"
#include "IEvents.h"
#include <list>

class BaseEvents : public IEvents
{
private:
	// TODO: Make the events dynamic. We shouldn't be hard-coding events here. Especially we need runtime events for in case of Timers.
    const uint16_t kRefAppId;
    const int kEventCapacity;
    const int kEventsCount;

    const int kEventUserIndex;
    const uint16_t kEventUser;

    const int kEventUSBIndex;
    const uint16_t kEventUSB;

    const int kEventTimerIndex;
    const OSEvents kEventTimer;

    const int kEventCardIndex;
    const uint16_t kEventCard;

    const int kEventTMSIndex;
    const uint16_t kEventTMS;

    const int kEventCardRemovalIndex;
    const uint16_t kEventCardRemoval;

    const int kEventKeyboardIndex;
    const OSEvents kEventKeyboard;

    const int kEventCtlsIndex;
    const uint16_t kEventCtls;

    const int kEventNetworkUpIndex;
    const uint16_t kEventNetworkUp;

    const int kEventCOM1Index;
    const OSEvents kEventCOM1;

protected:
    static pthread_mutex_t s_instanceMutex;
    BaseEvents();

public:
    static BaseEvents* getInstance();

public:
    ~BaseEvents();
    int waitForEvents(events::EventData& eventData);
    int waitForEvents(int timeout, events::EventData& eventData);
    void signalUIEvent(int regionId);
    void signalUSBEvent();
    void signalCardEvent();
    void signalTMSEvent();
    void signalCardRemovalEvent();
    void signalCtlsEvent(long ledState);
    void signalNetworkUpEvent();
    void signalCom1Event();

    void setCom1Handle(long handle);
    void initCom1Handle();
    virtual long startTimer(unsigned long timeout);
    virtual void stopTimer(long handle);

private:
    int mEventInitialed; // 0 = success,  minus values = error
    Event* mpEvents; // ALL events that we're interested in
    void createEventTypes();
    void initEvent(Event* pEvent, UID eventId, long handle);
    void deleteEventTypes();
    std::list<events::UIEventData> uiPendingEventsQueue;



private:
    // Static members for creating/getting singleton
    static BaseEvents* s_pInstance;
    pthread_mutex_t mEventLock;
};

#endif /* _BASEEVENTS_H_ */
