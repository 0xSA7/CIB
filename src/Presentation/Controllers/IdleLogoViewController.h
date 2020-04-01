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

protected:
	virtual int handleUIEvent(int retcode);
	virtual int handleCOM1Event();

};
} //namespace RefPayAppLogo

#endif /* RefPayAppLOGOVIEWCONTROLLER_H_ */
