
#ifndef _TEXTINPUTVIEWCONTROLLER_H
#define _TEXTINPUTVIEWCONTROLLER_H

#include "BViewController.h"
#include "Framework\Presentation\Views\Common4Views.h"

namespace generic
{

/**
 * The TextInput View Controller class provides user interface functionality for the App's screen using TextInput View
 * This class is derived from BViewController
 */
class TextInputViewController: public BViewController
{
public:

	/**
	 * class constructor
	 * Constructor calls the init()
	 */
	TextInputViewController();

	/**
	 * The destructor of the VC class, made virtual so that if any specific
     * cleanup operations that need to be performed can be overridden.
	 */
    virtual ~TextInputViewController();

	/** Function to initialize the VC. This should include the steps to setup
	 * data required to manipulated by the VC.
	 */
    void init();

    /**
     *      Sets the title in the AlertMessageView HTML
     *      @param[in] title as string
     */
	void setTitle(const std::string &header);

    /**
     *      Sets the header in the AlertMessageView HTML
     *      @param[in] header as string
     */
    void setHeader(const std::string &header);

    /**
     * Gets data from the input box
     * @param[out] returns the input data as string
     */
	std::string getData() { return m_strData; }
 protected:

    /**
     * is called from execute when any event is returned from getEvent
     * @param[in] event id started with EVENT_. The single event is passed
     */
    virtual int handleUIEvent(int retcode);

    /**
     * funtcion is called whenever EVENT_TIMER is received and the timer is for this object.
     * @param[in] takes a timer handler as a timer identifier
     */
    virtual int handleTimerEvent(long timerId);

	BaseView *view;

	std::string m_strData;
};

} // namespace
#endif /* _TEXTINPUTVIEWCONTROLLER_H */
