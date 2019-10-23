/*
 * scrollableImageController.h
 *
 *  Created on: Jul 24, 2018
 *      Author: Hisham Zaher
 */

#ifndef SRC_FRAMEWORK_PRESENTATION_CONTROLLERS_SCROLLABLEIMAGECONTROLLER_H_
#define SRC_FRAMEWORK_PRESENTATION_CONTROLLERS_SCROLLABLEIMAGECONTROLLER_H_

#include "AlertMessageViewController.h"

#include "Framework\Presentation\Views\ScrollableImageView.h"
namespace generic {

class scrollableImageController: public BViewController {
public:
	scrollableImageController(std::string aImage,std::string aTitle);
	virtual ~scrollableImageController();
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

	void init(std::string aImage,std::string aTitle);

	ScrollableImageView *view;
    int timeoutSec;
    AlertMessageViewControllerButton pressedButton;
    long mainTimeoutTimerId;
};

} /* namespace generic */

#endif /* SRC_FRAMEWORK_PRESENTATION_CONTROLLERS_SCROLLABLEIMAGECONTROLLER_H_ */
