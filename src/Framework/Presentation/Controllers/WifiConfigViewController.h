

#ifndef WIFICONFIGVIEWCONTROLLER_H_
#define WIFICONFIGVIEWCONTROLLER_H_

#include "MenuViewController.h"
#include "StatusVC.h"
#include "Framework\AppComponents\Network\wlan.h"

/**
 * The AlertMessage View Controller class provides user interface functionality for the App's wifi config setup screen
 * This class is derived from BViewController
 */
class WifiConfigViewController: public BViewController
{
public:

	/**
	 * class constructor
	 * Constructor calls the init()
	 */
    WifiConfigViewController();

	/**
	 * The destructor of the VC class, made virtual so that if any specific
     * cleanup operations that need to be performed can be overridden.
	 */
    virtual ~WifiConfigViewController();

	/** Function to initialize the VC. This should include the steps to setup
	 * data required to manipulated by the VC.
	 */
    virtual void init();

    /**
     *      Sets the title in the HTML
     *      @param[in] title as string
     */
    void setTitle(std::string title);

protected:

    /**
     * is called from execute when any event is returned from getEvent
     * @param[in] event id started with EVENT_. The single event is passed
     */
   virtual int handleUIEvent(int retcode);

	/**
	 * This function should contain the handling of the VC before execute() is called. this
	 * function is Invoked before execute() is called.
	 */
   virtual void preExecute();


private:
	void initNetworks();
	void initSSID();
	void initSecType();
	void initAuthAlgo();
	void initSecKey();

	void RefreshNetworks();

	const std::string NetworksViewId;
	const std::string SSIDViewId;
	const std::string SecTypeViewId;
	const std::string AuthAlgoViewId;
	const std::string SecKeyViewId;

	BaseView *networks_view_;
	BaseView *ssid_view_;
	BaseView *sec_type_view_;
	BaseView *auth_algo_view_;
	BaseView *sec_key_view_;

	std::string ssid_;
	std::string sec_key_;
	wlan::SecurityType sec_type_;

	wlan::Profile wlan_profile_;

	std::map<int, wlan::Profile *> map_wlan_networks_;

	generic::StatusVC scanning_msg_;
	void displayProgress(const char *message);
	bool DisplayErrorAndTryAgain();
};


#endif /* NIIVIEWCONTROLLER_H_ */
