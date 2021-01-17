	/*
 * LogoViewController.h
 *
 *  Created on: Apr 8, 2014
 *      Author: gssdev
 */

#ifndef LOGOVIEWCONTROLLER_H_
#define LOGOVIEWCONTROLLER_H_

#include <string>
#include <list>

#include "BViewController.h"
#include "Framework\AppComponents\Config\IConfigProvider.h"


const std::string LogoViewId = "logo";
const std::string ScreenSaverLogoViewId = "screen_saver";
const std::string InstallLogoViewId = "install";

namespace LogoVC {
	const std::string settingsBttnId = "bttn_settings_retcode";
	const std::string transtypeBttnId = "bttn_dots_retcode";
}
/**
 * The Idle View Controller class provides user interface functionality for the App's main screen
 */
class LogoViewController : public BViewController {

public:
	static const int SETTINGS;
	static const int TRANSACTION;
	static const int OK;
	static const int CANCEL;
	static const int CLEAR;
	static const int MENU;
	static const int CONFIGURATION;
	static const int WORKINGKEY;
	static const int SELECTAPP;
	static const int QR;
	static const int QR_MENU;
	static const int CURRENT_IP;
public:
	/**
	 * Class Constructor
	 */
	LogoViewController();

	/**
	 * Class Destructor
	 */
    virtual ~LogoViewController();

    /**
     *	Create / initialize components here
     *  Create View object, and add the view to the ViewController
     */
    virtual void init();

    /**
     * Returns the user input amount as unsigned long long
     */
    unsigned long long getAmount();


protected:
    /**
     * This function handles view events appropriately
     */
    virtual int handleUIEvent(int retcode) ;
    config::IConfigProvider* mConfigProvider;
private:
    /**
     * IConfigProvider interface member variable to get default configuration data
     */

    unsigned long long mAmount;
};

#endif /* LOGOVIEWCONTROLLER_H_ */
