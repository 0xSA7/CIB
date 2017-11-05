/*
 * NIIViewController.h
 *
 *  Created on: 05-May-2014
 *      Author: Vinnoth_K1
 */

#ifndef NIIVIEWCONTROLLER_H_
#define NIIVIEWCONTROLLER_H_

#include "BViewController.h"

/*!  */


/**
 * The NII View Controller class provides user interface functionality for the App's NII setup screens
 * This class is derived from BViewController
 */
class NIIViewController: public BViewController {
public:

	/**
	 * Class constructor
	 */
    NIIViewController();

	/**
	 * Class destructor
	 */
    virtual ~NIIViewController();

    /**
     * Create / initialize components here
     * Create View object, and add the view to the ViewController
     */
    virtual void init();

    /**
     * Function to set title in the HTML
     */
    void setTitle(std::string title);

protected:

	/**
	 * This function handles view events appropriately
	 */
    virtual int handleUIEvent(int retcode);

	/**
	 * This function handles timer events appropriately
	 */
    virtual int handleTimerEvent(long timerId);

private:

    /**
     * string variable to store the title
     */
    std::string title;

	/**
	 * integer variable to store timeout value in seconds
	 */
    int timeoutSec;

	/**
	 * static constant integer variable to store NII size
	 */
    static const int NIISize = 3;
};


#endif /* NIIVIEWCONTROLLER_H_ */
