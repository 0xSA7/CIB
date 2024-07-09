
#include "GridYesNoViewController.h"

#include <log/liblog.h>
#include <html/gui_error.h>
#include <html/gui.h>
#include "Framework\Presentation\UI\Translation.h"
#include "Framework\Presentation\UI\UIDefines.h"
#include "Framework\Core\Events\BaseEvents.h"
#include "Framework\Presentation\Views\GridYesNoView.h"

#include <unistd.h>

namespace generic
{

const int positiveButtonRetcode = -113;
const int negativeButtonRetcode = -114;


GridYesNoViewController::GridYesNoViewController(int layout) : BViewController(view_controller::vcIDKeyValueVC)
{
    init(layout);
}

GridYesNoViewController::~GridYesNoViewController()
{
}

void GridYesNoViewController::init(int layout)
{
	generic::GridYesNoView *gridView = new generic::GridYesNoView(layout);
    view = gridView;

    gridView->setYesBttnRetcode(VC_EVT_RET_YES);
	gridView->setNoBttnRetcode(VC_EVT_RET_NO);
	
	gridView->setPositiveButtonCaption("Yes");
	gridView->setNegativeButtonCaption("No");

    addView("main", view);
    setActiveViewByName("main");
}

void GridYesNoViewController::setPageSize(int size){
	((generic::GridYesNoView *)view)->setPageSize(size);
}
void GridYesNoViewController::addKeyValue(const std::string &key, const std::string &value)
{
	((generic::GridYesNoView *)view)->addKeyValue(key, value);
}

void GridYesNoViewController::setTitle(const std::string &title)
{
	view->setTitle(title);
}

void GridYesNoViewController::setHeader(const std::string &header)
{
    view->setHeader(header);
}

void GridYesNoViewController::setDisclaimer(const std::string &disclaimer){
	view->setDisclaimer(disclaimer);
}

void GridYesNoViewController::setPositiveCaption(const std::string &pos)
{
	((generic::GridYesNoView *)view)->setPositiveButtonCaption(pos);
}
void GridYesNoViewController::setNegativeCaption(const std::string &neg)
{
	((generic::GridYesNoView *)view)->setNegativeButtonCaption(neg);
}

int GridYesNoViewController::handleUIEvent(int retcode)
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

