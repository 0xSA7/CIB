

#ifndef _IVIEWCONTROLLER_H_
#define _IVIEWCONTROLLER_H_

#include "Framework\Presentation\Views\BaseView.h"
#include "iostream"
#include "map"

/**
 * This interface defines the basic functions that a View Controller(VC)
 * should implement.
 */

class IViewController
{

protected:


public:

	/** Function to initialize the VC. This should include the steps to setup
	 * data required to manipulated by the VC.
	 */
    virtual void init() = 0;
	
	/**
	 * This function should contain the core handling of the VC. Invoking this
	 * function will activate the VC to perform its tasks.
	 */
    virtual void execute() = 0;
	
	/**
	 * The destructor of the VC class, made virtual so that if any specific 
     * cleanup operations that need to be performed can be overridden.	 
	 */
	virtual ~IViewController() { };
	
    /**
     * is called from execute when any event is returned from getEvent
     * @param[in] event id started with EVENT_. The single event is passed
     */
    virtual void handleEvent(int event) = 0 ;

	/**
     * is called whenever EVENT_USER is received. the return code is taken from getCurrentViewRetcode.
     * @param[in] takes a retcode which is taken from current view by calling getCurrentViewRetcode
     */
    virtual void handleUIEvent(int retcode) = 0 ;

    /**
     * is called whenever EVENT_TIMER is received and the timer is for this object.
     * @param[in] takes a timerId as a timer identifier
     */
    virtual void handleTimerEvent(std::string timerId) = 0 ;

   /**
     * is called whenever event received is different from EVENT_USER and EVENT_TIMER.
     * @param[in] takes a eventmask which is taken from getEvent()
     */
    virtual void handleMiscEvent(int retcode) = 0 ;
};

#endif /* _IVIEWCONTROLLER_H_ */
