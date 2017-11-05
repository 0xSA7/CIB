/*
 * StaticIPConfigViewController.h
 *
 *  Created on: 04-May-2014
 *      Author: Vinnoth_K1
 */

#ifndef STATICIPCONFIGVIEWCONTROLLER_H_
#define STATICIPCONFIGVIEWCONTROLLER_H_

#include "MenuViewController.h"

/*!  */


/**
 * The StaticIPConfig View Controller class provides user interface functionality for the App's Static IP setup screens
 * This class is derived from MenuViewController
 */
class StaticIPConfigViewController: public MenuViewController
{
public:
	/**
	 * Class constructor
	 */
    StaticIPConfigViewController();

    /**
     * Create / initialize components here
     * Create View object, and add the view to the ViewController
     */
    virtual void init();

    /**
     * Function to set title in the HTML
     */
    void setTitle(std::string title);

	/**
	 * Class destructor
	 */
    virtual ~StaticIPConfigViewController();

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
	 * integer variable to store timeout value in seconds
	 */
    int timeoutSec;

    /**
     * string variable to store the title
     */
    std::string title;

    /**
     * Function returns the user input data from the view
     */
    std::string getDataFromView();

    /**
     * Function to initiate terminal IP setup
     */
    void initTerminalIP();

    /**
     * Function to initiate Subnet Mask setup
     */
    void initSubnetMask();

    /**
     * Function to initiate Gateway setup
     */
    void initGateway();

    /**
     * Function to initiate primary DNS setup
     */
    void initPrimaryDNS();

    /**
     * Function to initiate secondary DNS setup
     */
    void initSecondaryDNS();
};

#endif /* STATICIPCONFIGVIEWCONTROLLER_H_ */
