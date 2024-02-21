
#include "SelectCurrencyViewController.h"

#include <log/liblog.h>
#include <html/gui_error.h>
#include <html/gui.h>
#include "Framework\Presentation\UI\Translation.h"
#include "Framework\Presentation\UI\UIDefines.h"
#include "Framework\Core\Events\BaseEvents.h"
#include "Framework\Presentation\Views\SelectCurrencyView.h"

#include <unistd.h>

namespace generic
{

const int positiveButtonRetcode = -113;
const int negativeButtonRetcode = -114;


SelectCurrencyViewController::SelectCurrencyViewController() : BViewController(view_controller::vcIDKeyValueVC)
{
    init();
}

SelectCurrencyViewController::~SelectCurrencyViewController()
{
}

void SelectCurrencyViewController::init()
{
	generic::SelectCurrencyView *gridView = new generic::SelectCurrencyView();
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

void SelectCurrencyViewController::addKeyValue(const std::string &key, const std::string &value)
{
	((generic::SelectCurrencyView *)view)->addKeyValue(key, value);
}



void SelectCurrencyViewController::addExchangeRate(const std::string& exchangeRate){
	 view->setHtmlVariables("exchange_rate",exchangeRate);
}

void SelectCurrencyViewController::addMargin(const std::string& margin){
	 view->setHtmlVariables("margin",margin);
}

void SelectCurrencyViewController::addLocalFlag(const std::string& localFlag){
	 view->setHtmlVariables("local_flag",localFlag);
}


void SelectCurrencyViewController::addForeignFlag(const std::string& foreignFlag){
	 view->setHtmlVariables("foreign_flag",foreignFlag);
}



void SelectCurrencyViewController::addLocalAmount(const std::string& localAmount){
	 view->setHtmlVariables("local_amt",localAmount);
}


void SelectCurrencyViewController::addForeignAmount(const std::string& foreignAmount){
	 view->setHtmlVariables("foreign_amt",foreignAmount);
}



void SelectCurrencyViewController::setTitle(const std::string &title)
{
	view->setTitle(title);
}

void SelectCurrencyViewController::setHeader(const std::string &header)
{
    view->setHeader(header);
}


void SelectCurrencyViewController::setPositiveCaption(const std::string &pos)
{
	((generic::SelectCurrencyView *)view)->setPositiveButtonCaption(pos);
}
void SelectCurrencyViewController::setNegativeCaption(const std::string &neg)
{
	((generic::SelectCurrencyView *)view)->setNegativeButtonCaption(neg);
}

int SelectCurrencyViewController::handleUIEvent(int retcode)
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

