/*
 * signViewController.h
 *
 */

#ifndef signVIEWCONTROLLER_H_
#define signVIEWCONTROLLER_H_

#include <string>
#include <list>

#include "BViewController.h"


namespace vfiapp {
class signViewController : public BViewController  {

public:
	signViewController();
    virtual ~signViewController();

protected:
	/**
	 * Init() will be called from the BViewController::executte() before showing the view.
	 */
	virtual void Init();
	virtual int handleUIEvent(int retcode);
	
private:
	const static std::string viewID;
	int counter_;
};
} //namespace vfiapp

#endif /* signVIEWCONTROLLER_H_ */
