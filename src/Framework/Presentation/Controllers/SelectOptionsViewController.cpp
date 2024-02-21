
#include "SelectOptionsViewController.h"

#include <log/liblog.h>
#include <html/gui_error.h>
#include <html/gui.h>
#include "Framework\Presentation\UI\Translation.h"
#include "Framework\Presentation\UI\UIDefines.h"
#include "Framework\Core\Events\BaseEvents.h"
#include "Framework\Presentation\Views\SelectOptionView.h"

#include <unistd.h>

namespace generic
{

const int positiveButtonRetcode = -113;
const int negativeButtonRetcode = -114;


SelectOptionsViewController::SelectOptionsViewController() : BViewController(view_controller::vcIDKeyValueVC)
{
    init();
}

SelectOptionsViewController::~SelectOptionsViewController()
{
}

void SelectOptionsViewController::init()
{
	generic::SelectOptionView *gridView = new generic::SelectOptionView();
    view = gridView;

    gridView->setYesBttnRetcode(VC_EVT_RET_YES);
	//gridView->setNoBttnRetcode(VC_EVT_RET_NO);
	

	gridView->setForignBttnRetcode(VC_EVT_RET_FORIGN);
	gridView->setLocalBttnRetcode(VC_EVT_RET_LOCAL);

	//gridView->setPositiveButtonCaption("Yes");
	gridView->setNoBttnRetcode(VC_EVT_RET_NO);
	gridView->setNegativeButtonCaption("Cancel");

    addView("main", view);
    setActiveViewByName("main");
}

void SelectOptionsViewController::addKeyValue(const std::string &key, const std::string &value)
{
	((generic::SelectOptionView *)view)->addKeyValue(key, value);
}



void SelectOptionsViewController::addExchangeRate(const std::string& exchangeRate){
	 view->setHtmlVariables("exchange_rate",exchangeRate);
}

void SelectOptionsViewController::addMargin(const std::string& margin){
	 view->setHtmlVariables("margin",margin);
}

void SelectOptionsViewController::addLocalFlag(const std::string& localFlag){
	 view->setHtmlVariables("local_flag",localFlag);
}


void SelectOptionsViewController::addForeignFlag(const std::string& foreignFlag){
	 view->setHtmlVariables("foreign_flag",foreignFlag);
}



void SelectOptionsViewController::addLocalAmount(const std::string& localAmount){
	 view->setHtmlVariables("local_amt",localAmount);
}


void SelectOptionsViewController::addForeignAmount(const std::string& foreignAmount){
	 view->setHtmlVariables("foreign_amt",foreignAmount);
}



void SelectOptionsViewController::setTitle(const std::string &title)
{
	view->setTitle(title);
}

void SelectOptionsViewController::setHeader(const std::string &header)
{
    view->setHeader(header);
}


void SelectOptionsViewController::setPositiveCaption(const std::string &pos)
{
	((generic::SelectOptionView *)view)->setPositiveButtonCaption(pos);
}
void SelectOptionsViewController::setNegativeCaption(const std::string &neg)
{
	((generic::SelectOptionView *)view)->setNegativeButtonCaption(neg);
}

int SelectOptionsViewController::handleUIEvent(int retcode)
{
	DBGF_TRACE("TextInputViewController:handleUIEvent = [%d]", retcode);

    int returnVal = ContinueExecution;

    switch (retcode)
    {
		case VC_EVT_RET_YES:
			{
				DBGF_TRACE("handleUIEvent: Positive button has been pressed");
				setReturnType(VC_EVT_RET_YES);
				returnVal = TerminateExecution;
			}
			break;
		case VC_EVT_RET_FORIGN:
			{
				DBGF_TRACE("handleUIEvent: Forign button has been pressed");
				setReturnType(VC_EVT_RET_FORIGN);
				returnVal = TerminateExecution;
			}
			break;
		case VC_EVT_RET_LOCAL:
			{
				DBGF_TRACE("handleUIEvent: Local button has been pressed");
				setReturnType(VC_EVT_RET_LOCAL);
				returnVal = TerminateExecution;
			}
			break;
		case VC_EVT_RET_NO:
			{
				DBGF_TRACE("handleUIEvent: Negative button has been pressed");
				setReturnType(VC_EVT_RET_NO);
				returnVal = TerminateExecution;
			}
			break;
		// System values
		case vfigui::UI_ERR_WAIT_TIMEOUT:
			DBGF_TRACE("handleUIEvent skip this event (do nothing)")
			;
			break;
		case vfigui::UI_ERR_TIMEOUT:
		{
			setReturnType(VC_EVT_RET_TIMEOUT);
			returnVal = TerminateExecution;
			break;
		}
		default:
		{
			DBGF_TRACE("handleUIEvent unexpected retcode. refreshing...");
			scheduleRefreshView();
		}
	
    }

    return returnVal;
}

}

