
#ifndef _BViewController_H_
#define _BViewController_H_

#include "ViewControllerType.h"
#include "Framework\Presentation\Views\BaseView.h"
#include "Framework\Core\Events\IEvents.h"

namespace bviewControllerNS
{
	const std::string fullScreenLayout = "layout-default";
	const std::string mainLayout = "layout";
	const std::string filteringLayout = "layout-filter-buttons";
	const std::string statusLayout = "layout-with-status";
}

/**
 * This interface defines the basic functions that a View Controller(VC) should implement.
 */
class BViewController //: public app_controller::ApplicationContext
{
private:
	   static int idleTerminalTimeout;

public:

    BViewController(view_controller::VCID id);

    view_controller::VCID getID()
    {
        return _id;
    }

    int setTimer(std::string timerName, double timeoutInMillisecs);

    int cancelNamedTimer(std::string timerName);

    int cancelAllTimers();

    virtual void execute();

    virtual ~BViewController();

    ViewReturnCode getReturnType() const;

    virtual void enableBackBttn();

    /**
     * is called whenever EVENT_USER is received. the return code is taken from getCurrentViewRetcode.
     * @param[in] takes a retcode which is taken from current view by calling getCurrentViewRetcode
     */
    virtual int handleUIEvent(int retcode);

    /**
	 * is called whenever EVENT_KBD is received. the return code is taken from getCurrentViewRetcode.
	 */
	virtual int handleKeyboardEvent(int keycode);


    /**
	 *is called whenever EVENT_CARD is received.
	 */
	virtual int handleCardEvent();


	/**
	 * is called whenever EVENT_TMS is received.
	 */
	virtual int handleTMSEvent(int eventId);


    /**
     * is called whenever EVENT_ICC1_REM is received.
     */
    virtual int handleCardRemovalEvent();


    /**
     * is called whenever EVENT_TIMER is received and the timer is for this object.
     * @param[in] takes a timer handler as a timer identifier
     */
    virtual int handleTimerEvent(long timerId);


    /**
     * is called whenever EVENT_TIMER is received and the timer is for Idle VC object.
     * @param[in] takes a timer handler as a timer identifier
     */
//    virtual int handleAutoTimerEvents(long timerId);


    /**
     * is called whenever event received is different from EVENT_USER and EVENT_TIMER.
     * @param[in] takes a eventmask which is taken from getEvent()
     */
    virtual int handleCtlsEvent(long ledState);

    virtual int handleNetworkUpEvent();

    virtual int handleMiscEvent(int eventMask);

    virtual int handleCOM1Event();

    static void setFacingType(generic::FacingType facingType);
    static generic::FacingType getFacingType();

    void setBackButtonStatus(generic::ButtonStatus status);

    static void setIdleTerminalTimeout(int );
    static int getIdleTerminalTimeout( );

protected:
    virtual void init();
    virtual void preExecute();
    virtual void postExecute();
    static const int TerminateExecution = 1 ;
    static const int ContinueExecution = 0 ;
    std::string backBttnName;
    static generic::FacingType _facingType;
    static void setWaitEventTimeout(int timeout);	//Alhassan_210121
	/*
	* Specifies the events to which the VC should listen.
	*/
	int eventMask;

	void addView(std::string name, BaseView *view) ;
	void addView(BaseView *view) ;

	void setActiveView(BaseView *view) ;
	void setActiveViewByName(std::string name) ;

	BaseView *getView(std::string viewId) ;
	BaseView *getActiveView() ;
    void scheduleRefreshView() { needToRefreshView = true ; }
    void scheduleShowView() { needToShowView = true ; }

    void scheduleNextPageView();
    void schedulePrevPageView();

    /**
     * this function has to call currentView->getReturnCode. Since every VC may have different view(s)
     * its their responsibility to provide a return code of the current visible view.
     * @param[out] returns a code from current view
     */
    // made it temporary. later the view's cb should get the return code
    // and then provide as a part of event data
    virtual int getActiveViewRetcode(int requestId);

    /**
     * sets the return type of the current VC
     * @param[in] the new value of return type
     */
    virtual void setReturnType(ViewReturnCode returnType);

    /**
     * should return the list of time to be initialised and start from execute
     */
    virtual void startTimers() { } ;

    void handleSingleCharClear();

    virtual void displayView();
    void setVCLayout(const std::string layout);

protected:
    std::string vcLayout;
	static std::string currentLayout;


    virtual void beforeWaitEvent() { }
    virtual void afterWaitEvent() { }
    virtual int getEvent(events::EventData& eventData);	//Alhassan_210121
private:
    view_controller::VCID _id;
	std::map<std::string, BaseView *> managedViews;
	BaseView* activeView ;
	ViewReturnCode returnType;
	bool needToShowView ;
	bool needToRefreshView ;
    void refreshActiveView() ;
    void showActiveView() ;

	/**
	 * Stays idle until any of events within eventMast occur.
	 * @param[out] Returns eventMast or occurred events
	 */
	//int getEvent(events::EventData& eventData);

	/**
	 * is called from execute when any event is returned from getEvent
	 * @param[in] event id started with EVENT_. The single event is passed
	 */
	void handleEvent(int event);

	static long m_iWaitEventTimeout;	//Alhassan_210121
};

//typedef AbstractFactory<BViewController, int> VCFactory2;

#define REGISTER_VC2(className, vcID)													\
		BViewController *Create##className() { return new className; }					\
	namespace																			\
{																						\
	bool ___bReg = VCFactory2::GetInstance()->Register(vcID, Create##className);		\
}

#endif /* _BASEVIEWCONTROLLER2_H_ */
