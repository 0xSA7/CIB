/*
 * signViewController.cpp
 *
 */
#include "../Views/signView.h"
#include "signViewController.h"
#include <log/liblog.h>
#include <stdio.h>

using namespace vfiapp;
const std::string signViewController::viewID = "signView";

signViewController::signViewController() : BViewController(view_controller::vcSignatureViewController) {
	counter_ = 0;
	Init();
	DBGF_TRACE("signViewController 1");
}

signViewController::~signViewController() {
	DBGF_TRACE("signViewController 2 ");
}

void signViewController::Init() {
	DBGF_TRACE("signViewController Init");
	signView* view = new signView(
			viewID,
							"VDE", 
							"Hello World", 
							"Click Test button to test", 
							"", 
							"Test"
						);

	// The BViewController takes care of the deletion of all the views that are added.
	counter_ = 0;
    addView(view->getID(), view);
    //setActiveView(view);
    DBGF_TRACE("signViewController Init ViewID %s",view->getID().c_str());
    setActiveViewByName(view->getID());
}

int signViewController::handleUIEvent(int eventCode) {
	char text[100] = {NULL};
	DBGF_TRACE("handleUIEvent: eventCode %d", eventCode);

	signView* view = (signView*) getActiveView();

	switch (eventCode) {
	case signView::RetCodeStart:
		counter_++;
		sprintf(text, "Button Press Count = %d", counter_);
		view->SetBodyText(text);
		break;

	case signView::RetCodeCancel:
		counter_--;
		sprintf(text, "Button Press Count = %d", counter_);
		view->SetBodyText(text);
		break;
	case 0:
		view->SaveSign();
		return TerminateExecution;
	case 1:
			view->setSign();
			break;
	}
	// This will refresh the view
	scheduleRefreshView();

	// ContinueExecution will ensure that you remain in this ViewController and keep getting events
	return ContinueExecution;
}

