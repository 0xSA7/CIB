
#ifndef _ALERTYESNOVIEWCONTROLLER_H
#define _ALERTYESNOVIEWCONTROLLER_H

#include "BViewController.h"
#include "Framework\Presentation\Views\Common4Views.h"

namespace generic {

/**
 * The AlertYesNo View Controller class provides user interface functionality for the App's screen using AlertYesNo View
 * This class is derived from BViewController
 */

class AlertYesNoViewController: public BViewController {
public:
	/**
	 * class constructor
	 * Constructor calls the init()
	 */
	AlertYesNoViewController();

	/**
	 * class destructor
	 */
    virtual ~AlertYesNoViewController();

    /**
     * Create / initialize components here
     * Create View object, and add the view to the ViewController
     * init() is called from the constructor
     */
    void init();

    /**
     *      Sets the title in the HTML
     *      @param[in] title as string
     */
	void setTitle(const std::string &header);

    /**
     *      Sets the header in the HTML
     *      @param[in] header as string
     */
    void setHeader(const std::string &header);

    /**
     *      Sets the body message in the HTML
     *      @param[in] message as string
     */
    void setMessage(const std::string &message);


    /**
     *      Sets the Icon type in the HTML
     *      @param[in] iconType (list of common iconType are defined in Common4Views.h)
     */
	void setIconType(IconType iconType);

    /**
     *      Sets the timeout in seconds
     *      @param[in] timeoutSec timeout in sec
     */
    void setTimeout(int timeoutSec);

 protected:

	 /**
	 * This function is a virtual function, to be implemented by the ViewControllers.
	 * The handleUIEvent gets called when a EVENT_USER is received (e.g.: User presses a button, etc.,)
	 * @param[in]  retcode - The result of the dialog. Typically an ID of a button.
	 * @return The implementing class should return ContinueExecution or TerminateExecution.
	 * The execute() function will return if you return TerminateExecution.
	 */
    virtual int handleUIEvent(int retcode);

    /**
     * This function is a virtual function, to be implemented by the ViewControllers
     * funtcion is called whenever EVENT_TIMER is received and the timer is for this object.
     * @param[in] timerId takes a timer handler as a timer identifier
     * @return The implementing class should return ContinueExecution or TerminateExecution.
	 * The execute() function will return if you return TerminateExecution.
     */
    virtual int handleTimerEvent(long timerId);


    virtual void startTimers() ;

	int timeoutSec;
	long mainTimeoutTimerId;

	BaseView *view;
};

} // namespace
#endif /* _ALERTYESNOVIEWCONTROLLER_H */
