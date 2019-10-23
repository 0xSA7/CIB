/*
 * ButtonsVC.h
 *
 *  Created on: Jun 17, 2014
 *      Author: Alex Paniutin
 */

#ifndef BUTTONSVC_H_
#define BUTTONSVC_H_

#include <string>
#include <vector>

#include "BViewController.h"
#include "Framework\Presentation\Views\ButtonsView.h"
#include "Framework\Presentation\Views\Button.h"

namespace generic {

/**
 * The Buttons View Controller class provides user interface functionality for the App's ButtonsView
 * This class is derived from BViewController
 */
class ButtonsVC: public BViewController {
public:

	/**
	 * class constructor
	 * Constructor calls the init()
	 */
    ButtonsVC(ButtonsViewStyle style=FLAT_MENU_STYLE);

	/**
	 * class destructor
	 */
    virtual ~ButtonsVC();

    void addButton(const Button &button);
    void addButton(const ImageButton &button);
    Button getSelectedButton() const;

    /**
     *      Sets the title in the HTML
     *      @param[in] title as string
     */
    void setTitle(const std::string &title);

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

    void setExtraButton(const Button &button, ButtonStyle buttonStyle);

    // just for demo

protected:

    /**
     * Create / initialize components here
     * Create View object, and add the view to the ViewController
     * init() is called from the constructor
     */
    virtual void init(ButtonsViewStyle style=FLAT_MENU_STYLE);

	 /**
	 * This function is a virtual function, to be implemented by the ViewControllers.
	 * The handleUIEvent gets called when a EVENT_USER is received (e.g.: User presses a button, etc.,)
	 * @param[in]  retcode - The result of the dialog. Typically an ID of a button.
	 * @return The implementing class should return ContinueExecution or TerminateExecution.
	 * The execute() function will return if you return TerminateExecution.
	 */
    virtual int handleUIEvent(int returnCode);

    /**
     * This function is a virtual function, to be implemented by the ViewControllers
     * funtcion is called whenever EVENT_TIMER is received and the timer is for this object.
     * @param[in] timerId takes a timer handler as a timer identifier
     * @return The implementing class should return ContinueExecution or TerminateExecution.
	 * The execute() function will return if you return TerminateExecution.
     */
    virtual int handleTimerEvent(long timerId);

    /**
     * This function is a virtual function, to be implemented by the ViewControllers
     * is called whenever event received is different from EVENT_USER and EVENT_TIMER.
     * @param[in] takes a eventmask which is taken from getEvent()
     * @return The implementing class should return ContinueExecution or TerminateExecution.
	 * The execute() function will return if you return TerminateExecution.
     */
    virtual int handleMiscEvent(int eventMask);

    /**
     * checks if retcode is related to any button from the list
     * @param[in]  retcode - The result of the dialog. Typically an ID of a button.
     * returns true if retcode is found in one of the buttons
     */
    bool checkSelectedButton(int returnCode);

    std::vector<Button *> buttonsList;

    // this may be private but we need a separate function like chekcForButtonRetcode
    Button *selectedItem;

private:
    ButtonsView* getCurrentView();
};

}

#endif /* BUTTONSVC_H_ */
