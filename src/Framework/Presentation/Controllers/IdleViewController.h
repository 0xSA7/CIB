	/*
 * IdleViewController.h
 *
 *  Created on: Apr 8, 2014
 *      Author: gssdev
 */

#ifndef IDLEVIEWCONTROLLER_H_
#define IDLEVIEWCONTROLLER_H_

#include <string>
#include <list>

#include "BViewController.h"
#include "Framework\AppComponents\Config\IConfigProvider.h"
#include "Framework\Core\Shared\Common.h"

const std::string IdleViewId = "idle";
const std::string ScreenSaverViewId = "screen_saver";
const std::string InstallViewId = "install";

namespace idleVC {
	const std::string settingsBttnId = "bttn_settings_retcode";
	const std::string transtypeBttnId = "bttn_dots_retcode";
}
/**
 * The Idle View Controller class provides user interface functionality for the App's main screen
 */
class IdleViewController : public BViewController {

public:
	static const int SETTINGS;
	static const int TRANSACTION;
	static const int OK;
	static const int CANCEL;
	static const int CLEAR;

public:
	/**
	 * Class Constructor
	 */
    IdleViewController();

	/**
	 * Class Destructor
	 */
    virtual ~IdleViewController();

    /**
     *	Create / initialize components here
     *  Create View object, and add the view to the ViewController
     */
    virtual void init(common::TransactionType Type);

    /**
     * Returns the user input amount as unsigned long long
     */
    unsigned long long getAmount();

    common::TransactionType getTrxType();
protected:
    /**
     * This function handles view events appropriately
     */
    virtual int handleUIEvent(int retcode) ;

private:
    /**
     * IConfigProvider interface member variable to get default configuration data
     */
    config::IConfigProvider* mConfigProvider;
    unsigned long long mAmount;
    common::TransactionType trxType;
};

#endif /* IDLEVIEWCONTROLLER_H_ */
