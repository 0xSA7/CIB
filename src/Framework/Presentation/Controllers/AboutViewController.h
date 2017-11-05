/*
 * File: AboutViewController.h
 * Creation Date: 08/12/2014
 * Author: Manoj Gupta
 *
 */

#ifndef _AboutViewController_H_
#define _AboutViewController_H_

#include "BViewController.h"
#include "Framework\Presentation\Views\ScrollGridView.h"
#include <sysinfo/sysinfo.h>
#include <com/libcom.h>

/*!  */

namespace AboutViewControllerNS {
    const int maxSysStrLen = 32;

    /**
     * String type system properties
     */
    enum InfoID {
            ABOUT_OS_VERSION,
            ABOUT_EOS_VERSION,
            ABOUT_SEC_VERSION,
            ABOUT_SEC_API_VERSION,
            ABOUT_SEC_COMP_VERSION,
            ABOUT_SEC_HOST_VERSION,
        };

}
/**
 * The About View Controller class provides user interface functionality for the App's About screen
 * This class is derived from BViewController
 */
class AboutViewController: public BViewController {
public:
	/**
	 * Class Constructor
	 */
	AboutViewController();

	/**
	 * Class Destructor
	 * Constructor calls the init()
	 */
    virtual ~AboutViewController();

protected:

    /**
    * This function is a virtual function, to be implemented by the ViewControllers.
    * The handleUIEvent gets called when a EVENT_USER is received (e.g.: User presses a button, etc.,)
    * @param[in]  retcode - The result of the dialog. Typically an ID of a button.
    * @return The implementing class should return ContinueExecution or TerminateExecution.
    * The execute() function will return if you return TerminateExecution.
    */
    virtual int handleUIEvent(int retcode);

private:
    const static std::string viewID;
    int m_SupportedCommsInterfaces;

    void init();
    void FetchApplicationParameters();
    void FetchBatteryParameters();
    void FetchGprsParameters();
    void FetchModuleInfo();
	void FetchPlatformInfo();
	void FetchDialInfo();
    std::string GetSysDataStr(vfisysinfo::SYSPropertyString prop);
    std::string GetDevicePropertyStr(com_DeviceProperityString prop);
    generic::ScrollGridView *GetCurrentView();
    std::map<AboutViewControllerNS::InfoID, std::string> infoTable;
};

#endif /* _AboutViewController_H_ */
