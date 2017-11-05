/*
 * GprsConfigViewController.h
 *
 *  Created on: 05-May-2014
 *      Author: Vinnoth_K1
 */

#ifndef GPRSCONFIGVIEWCONTROLLER_H_
#define GPRSCONFIGVIEWCONTROLLER_H_
#include "MenuViewController.h"

/*!  */

/**
 * The GprsConfig View Controller class provides user interface functionality for the App's GPRS setup screens
 * This class is derived from MenuViewController
 */

class GprsConfigViewController: public MenuViewController {
public:
	/**
	 * Class constructor
	 */
    GprsConfigViewController();

	/**
	 * Class constructor
	 */
    virtual ~GprsConfigViewController();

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
	 * This function handles Menu events appropriately
	 */
    virtual int handleMenuEvent(int retcode);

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
     * Function returns the user input data from the view
     */
    std::string getDataFromView();

    /**
     * Function to initiate phone number setup
     */
    void initPhoneNumber();

    /**
     * Function to initiate APN setup
     */
    void initAPN();

    /**
     * Function to initiate user name setup
     */
    void initUsername();

    /**
     * Function to initiate password setup
     */
    void initPassword();
};

#endif /* GPRSCONFIGVIEWCONTROLLER_H_ */
