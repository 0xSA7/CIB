	/*
 * StartIdleViewController.h
 *
 */

#ifndef RefPayAppLOGOVIEWCONTROLLER_H_
#define RefPayAppLOGOVIEWCONTROLLER_H_

#include <string>
#include <list>

#include "Framework\Presentation\Controllers\LogoViewController.h"


namespace RefPayAppLogo {
class RefPayAppLogoViewController : public LogoViewController {

public:
	RefPayAppLogoViewController();
	virtual ~RefPayAppLogoViewController();

	int handleTimerEvent(long timerId);
	void startTimers(long long aSeconds=120);
	int  cancelAllTimers();
	void resetPeriodicPreoccessing();
	void setPeriodicPreoccessing(long long nearstSttelDateTime);
private:
	long ReprotUpdateSuccessTimerId;
	long SettlementTimerId;
protected:
	virtual int handleUIEvent(int retcode);
	virtual int handleCOM1Event();
    int DoReportUpdateSuccess();


};
} //namespace RefPayAppLogo

#endif /* RefPayAppLOGOVIEWCONTROLLER_H_ */
