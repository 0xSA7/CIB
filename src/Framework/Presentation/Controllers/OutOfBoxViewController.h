/*
 * OutOfBoxViewController.h
 *
 *  Created on: 24-Apr-2014
 *      Author: vinnoth_k1
 */

#ifndef OUTOFBOXVIEWCONTROLLER_H_
#define OUTOFBOXVIEWCONTROLLER_H_

#include "MenuViewController.h"

struct SetupInfo {
	std::string strHostIP;
	std::string strHostPort;
	bool useSSL;
};

extern const std::string SelectCommsViewId;

/**
 * The OutOfBox View Controller class provides user interface functionality for the App's out of box setup screens
 * This class is derived from MenuViewController
 */
class OutOfBoxViewController : public MenuViewController {
public:
	/**
	 * Class Constructor
	 */
    OutOfBoxViewController(bool bCancellable = false);

    /**
     * Class Destructor
     */
    virtual ~OutOfBoxViewController();

    /**
     * Create / initialize components here
     * Create View object, and add the view to the ViewController
     */
    virtual void init();

    /**
     * This function fetches Host IP, Port and SSL info
     */
	void GetSetupInfo(SetupInfo &si);

	/**
	 * Set to true when the out of box setup is complete
	 */
	inline bool IsCompleted() { return m_bCompleted; }

	/**
	 * This function reset the terminal to default settings
	 */
	bool ResetTerminal();

protected:

	/**
	 * This function handles view events appropriately
	 */
    virtual int handleMenuEvent(int retcode);

    /**
     * function handles timer events appropriately
     */
    virtual int handleTimerEvent(long timerId);

    /**
     * function handles network up events appropriately
     */
	virtual int handleNetworkUpEvent();

    //virtual void beforeNavigation(const std::string &sourceViewId, const std::string &destinatinoViewId);
    //virtual void afterNavigation(const std::string &sourceViewId, const std::string &destinatinoViewId);

private:
	/**
	 * Function to initiate DHCP settings
	 */
	void doDHCP();

    int m_TimeoutSec;
    int noTimeoutValue;

	bool m_bCompleted;
	bool m_bCancellable;
protected:
	/**
	 * Function to initiate Out of Box setup
	 */
	void initTerminalSetupRequired();

	/**
	 * Function to initiate Terminal ID setup
	 */
	void initGetTerminalId();

	/**
	 * Function to select communication setup
	 */
	void initSelectComms();

	/**
	 * Function to initiate ethernet settings
	 */
    void initEthernetSettings();

    /**
     * Funtions fetches terminal's PPID
     */
	void GetPPIDInfo(std::string& keyPPIDInfoTxt);

	/**
	 * Function to determine if the terminal is a mobile device
	 */
	bool isMobileDevice();

	/**
	 * Function to determine if battery is present in the termianl
	 */
	bool IsBatteryPresent();

	SetupInfo m_si;
	int m_SupportedCommsInterfaces;

	/**
	 * Function fetches communication parameters
	 */
	std::string GetDeviceCommunicationParameters();

	/**
	 * Function fetches battery parameters
	 */
	std::string GetBatteryParameters();

};

#endif /* OUTOFBOXVIEWCONTROLLER_H_ */
