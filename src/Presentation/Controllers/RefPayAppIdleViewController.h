	/*
 * StartIdleViewController.h
 *
 */

#ifndef RefPayAppIDLEVIEWCONTROLLER_H_
#define RefPayAppIDLEVIEWCONTROLLER_H_

#include <string>
#include <list>

#include "Framework\Presentation\Controllers\IdleViewController.h"


namespace RefPayApp {
class RefPayAppIdleViewController : public IdleViewController {

public:
	RefPayAppIdleViewController();
    virtual ~RefPayAppIdleViewController();

protected:
	virtual int handleUIEvent(int retcode);

};
} //namespace RefPayApp

#endif /* RefPayAppIDLEVIEWCONTROLLER_H_ */
