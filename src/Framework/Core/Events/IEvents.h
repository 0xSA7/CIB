/*
 *	This interface is implemented by BaseEvents which is a singleton.
 *	So this BaseEvents will be used for wait and signaling events.
 *	The BaseViewController (and its child classes) can use the BaseEvents
 *	for wait, and the BaseView (and its children) can use this to signal using
 *	onXXEvent()
 *
 *	IEvents.h
 *
 *	Created on: June 18, 2014
 *	Author: John Gummadi
 */

#ifndef _IEVENTS_H_
#define _IEVENTS_H_

namespace events
{
	struct EventData
	{
		int eventMask;

		long raisedHandle; // For Timer Event, this will be the raised Timer Handle.

		// UI event data
		// TODO: add any UI event out data here
		int uiRegionId;

		// Card event data
		// TODO: add any card event out data here
	};

	struct UIEventData
	{
	    UIEventData(int regionId)
	    {
	        uiRegionId = regionId;
	    };
	    int uiRegionId;
	};
}

class IEvents
{
public:
	virtual int waitForEvents(events::EventData& eventData) = 0;
	virtual int waitForEvents(int timeout, events::EventData& eventData) = 0;
	virtual void signalUIEvent(int regionId) = 0;
	virtual void signalUSBEvent() = 0;
	virtual void signalCardEvent() = 0;
	virtual void signalTMSEvent() = 0;
	// TODO: Add other events as needed
	
	// included later when new ADK event component is added to Artifactory 
	virtual long startTimer(unsigned long timeout) = 0;
	virtual void stopTimer(long handle) = 0;
};

#endif /* _IEVENTS_H_ */
