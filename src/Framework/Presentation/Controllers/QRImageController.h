/*
 * QRImageController.h
 *
 *  Created on: Sep 13, 2019
 *      Author: Lenovo
 */

#ifndef SRC_FRAMEWORK_PRESENTATION_CONTROLLERS_QRIMAGECONTROLLER_H_
#define SRC_FRAMEWORK_PRESENTATION_CONTROLLERS_QRIMAGECONTROLLER_H_

#include "BViewController.h"

#include "AlertMessageViewController.h"

#include "Framework\Presentation\Views\QRView.h"
namespace generic {

class QRImageController: public BViewController {
public:
	QRImageController(std::string aQRISO,std::string aTitle);
	virtual ~QRImageController();

	 void setTimeout(int timeoutSec);
	 void executeIPN(std::string amount, std::string time);
protected:

	 /**
	 * This function is a virtual function, to be implemented by the ViewControllers.
	 * The handleUIEvent gets called when a EVENT_USER is received (e.g.: User presses a button, etc.,)
	 * @param[in]  retcode - The result of the dialog. Typically an ID of a button.
	 * @return The implementing class should return ContinueExecution or TerminateExecution.
	 * The execute() function will return if you return TerminateExecution.
	 */
   virtual int handleUIEvent(int retcode);
   int handleTimerEvent(long timerId);
   void startTimers();
private:

	void init(std::string aQRISO,std::string aTitle);

	QRView *view;
    int timeoutSec;
    AlertMessageViewControllerButton pressedButton;
    long mainTimeoutTimerId;
};

} /* namespace generic */

#endif /* SRC_FRAMEWORK_PRESENTATION_CONTROLLERS_QRIMAGECONTROLLER_H_ */
