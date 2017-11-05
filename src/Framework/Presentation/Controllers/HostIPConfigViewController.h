/*
 * HostIPConfigViewController.h
 *
 *  Created on: 05-May-2014
 *      Author: Vinnoth_K1
 */

#ifndef HOSTIPCONFIGVIEWCONTROLLER_H_
#define HOSTIPCONFIGVIEWCONTROLLER_H_

#include "MenuViewController.h"


class HostIPConfigViewController: public MenuViewController
{
public:
    HostIPConfigViewController();

    virtual ~HostIPConfigViewController();

    virtual void init();

    void setTitle(std::string title);

	std::string getIP() { return strIP; }
	std::string getPort() { return strPort; }
	bool getUseSSL() { return UseSSL; }

protected:

    virtual int handleMenuEvent(int retcode);
    virtual int handleTimerEvent(long timerId);
    virtual void startTimers();

private:

	std::string strIP;
	std::string strPort;
	bool UseSSL;

    int timeoutSec;
    std::string title;
   // config::ConfigManager *cMgr;
    std::string primaryMedia;
    std::string getDataFromView();
    void initIPType();
    void initIP();
    void initURL();
    void initPort();
    void initUseSSL();
    void initIpMedia();
};


#endif /* HOSTIPCONFIGVIEWCONTROLLER_H_ */
