/*
 * CommsSettingsViewController.h
 *
 *  Created on: 30-Apr-2014
 *      Author: vinnoth_k1
 */

#ifndef COMMSSETTINGSVIEWCONTROLLER_H_
#define COMMSSETTINGSVIEWCONTROLLER_H_

#include "OutOfBoxViewController.h"

/**
 * The Comms Setting View Controller class provides user interface functionality for the App's Communication settings screen
 * This view controller is derived from OutOfBoxViewController
 */
class CommsSettingsViewController: public OutOfBoxViewController {
public:
	/**
	 * Class Constructor
	 */
    CommsSettingsViewController();
    /**
     * Class Destructor
     */
    ~CommsSettingsViewController();

    /**
	 * Create / initialize components here
	 * Create View object, and add the view to the ViewController
	 */
    void init();
};

#endif /* COMMSSETTINGSVIEWCONTROLLER_H_ */
