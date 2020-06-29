/*
 * File: AlertMessageViewController.h
 * Creation Date: Mar 14, 2015
 * Author: t_manojg1
 *
 */

#ifndef _AlertMessageViewController_H_
#define _AlertMessageViewController_H_

#include "BViewController.h"
#include "Framework\Presentation\Views\AlertMessageView.h"
#include "Framework\Presentation\Views\AlertMessageView.h"
#include "Framework\Presentation\Views\Common4Views.h"

namespace generic {
/**
 * String type button properties
 */
enum AlertMessageViewControllerButton {
    M_UNDEFINED_ALERT_BUTTON = 0,
    M_POSITIVE_ALERT_BUTTON = 1,
    M_NEGATIVE_ALERT_BUTTON,
    M_EXTRA_ALERT_BUTTON
};

/**
 * The AlertMessage View Controller class provides user interface functionality for the App's screen using AlertMessage View
 * This class is derived from BViewController
 */

class AlertMessageViewController: public BViewController {
public:
	/**
	 * class constructor
	 * Constructor calls the init()
	 */
	AlertMessageViewController();

	/**
	 * class destructor
	 */
    virtual ~AlertMessageViewController();

    /**
     *      Sets the title in the AlertMessageView HTML
     *      @param[in] title as string
     */
    void setTitle(const std::string &title);

    /**
     *      Sets the header in the AlertMessageView HTML
     *      @param[in] header as string
     */
    void setHeader(const std::string &header);

    /**
     *      Sets the body message in the AlertMessageView HTML
     *      @param[in] message as string
     */
    void setMessage(const std::string &message);

    /**
     *      Sets the timeout in seconds
     *      @param[in] timeoutSec timeout in sec
     */
    void setTimeout(int timeoutSec);

    /**
     *      Sets the Icon type in the AlertMessageView HTML
     *      @param[in] iconType (list of common iconType are defined in Common4Views.h)
     */
    void setIconType(IconType iconType);

    /**
     *      Sets the negative button caption in the AlertMessageView HTML
     *      @param[in] caption as string
     */
    void setNegativeButtonCaption(const std::string &caption);

    /**
     *      Sets the positive button caption in the AlertMessageView HTML
     *      @param[in] caption as string
     */
    void setPositiveButtonCaption(const std::string &caption);

    /**
     *      Sets the extra button style in the AlertMessageView HTML
     *      @param[in] style from the list of common ButtonStyle defined in Common4Views.h
     */
    void setExtraButtonStyle(ButtonStyle style);

    /**
     *      Sets the extra button style caption in the AlertMessageView HTML
     *      @param[in] caption as string
     */
    void setExtraButtonCaption(const std::string caption);

    /**
     *      Sets the display warning message in the AlertMessageView HTML
     *      @param[in] title display warning message title as string
     *      @param[in] display warning message as string
     */
    static void displayWarning(const std::string &title,
                               const std::string &message);

    /**
     *      Sets the display detailed warning message in the AlertMessageView HTML
     *      @param[in] title display detailed warning message title as string
     *      @param[in] header display detailed warning message header as string
     *      @param[in] display detailed warning message as string
     *      @param[in] timeout=10 timeout in seconds
     *
     */
    static void displayDetailedWarning(const std::string &title, const std::string &header,
                                 const std::string &message,int timeout=10);

    /**
     *      Sets the display error message in the AlertMessageView HTML
     *      @param[in] title display error message title as string
     *      @param[in] display error message as string
     */
    static int displayError(const std::string &title,
                            const std::string &message,int timeout=3);

    /**
     *      Sets the display detailed error message in the AlertMessageView HTML
     *      @param[in] title display detailed error message title as string
     *      @param[in] header display detailed error message header as string
     *      @param[in] display detailed error message as string
     *      @param[in] timeout=5 timeout in seconds
     */
    static int displayDetailedError(const std::string &title, const std::string &header,
                             const std::string &message,int timeout=5);

    /**
     *      Sets the display status in the AlertMessageView HTML
     *      @param[in] header display status header as string
     *      @param[in] message display status message as string
     */
    static void displayStatus(const std::string &header, const std::string &message);

    /**
     *      Sets the display notification in the AlertMessageView HTML
     *      @param[in] title display title as string
     *      @param[in] message display notification message as string
     */
    static void displayNotification(const std::string &title,
                                    const std::string &message);

protected:
    /**
     * Create / initialize components here
     * Create View object, and add the view to the ViewController
     * init() is called from the constructor
     */
    void init();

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

    /**
     * funtcion should return the list of time to be initialized and start from execute
     */
    virtual void startTimers() ;

    int timeoutSec;
    AlertMessageViewControllerButton pressedButton;
    AlertMessageView *view;
    long mainTimeoutTimerId;
};

} // namespace
#endif /* _AlertMessageViewController_H_ */
