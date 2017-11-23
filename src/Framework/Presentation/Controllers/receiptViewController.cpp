/*
 * receiptViewController.cpp
 *
 */
#include "../Views/receiptView.h"
#include "receiptViewController.h"
#include <log/liblog.h>
#include <stdio.h>

using namespace vfiapp;
const std::string receiptViewController::viewID = "receiptView";

receiptViewController::receiptViewController(const vfiafc::TransactionParams& params,transaction::GenericDataContainer * dataContainer) : BViewController(view_controller::vcSignatureViewController) {
	counter_ = 0;
	Init(params,dataContainer);
	DBGF_TRACE("receiptViewController 1");
}

receiptViewController::~receiptViewController() {
	DBGF_TRACE("receiptViewController 2 ");
}

void receiptViewController::Init(const vfiafc::TransactionParams& params,transaction::GenericDataContainer * dataContainer) {
	DBGF_TRACE("receiptViewController Init");
	receiptView* view = new receiptView(viewID,params,dataContainer);

	// The BViewController takes care of the deletion of all the views that are added.
	counter_ = 0;
    addView(view->getID(), view);
    //setActiveView(view);
    DBGF_TRACE("receiptViewController Init ViewID %s",view->getID().c_str());
    setActiveViewByName(view->getID());
}

int receiptViewController::handleUIEvent(int eventCode) {
	char text[100] = {NULL};
	DBGF_TRACE("handleUIEvent: eventCode %d", eventCode);

	receiptView* view = (receiptView*) getActiveView();

	switch (eventCode) {
	case 1:
		return TerminateExecution;



	}
	// This will refresh the view
	scheduleRefreshView();

	// ContinueExecution will ensure that you remain in this ViewController and keep getting events
	return ContinueExecution;
}

