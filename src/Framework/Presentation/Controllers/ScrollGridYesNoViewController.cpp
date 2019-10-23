
#include "ScrollGridYesNoViewController.h"

#include <log/liblog.h>
#include <html/gui_error.h>
#include <html/gui.h>
#include "Framework\Presentation\UI\Translation.h"
#include "Framework\Presentation\UI\UIDefines.h"
#include "Framework\Core\Events\BaseEvents.h"
#include "Framework\Presentation\Views\ScrollGridYesNoView.h"

#include <unistd.h>

namespace generic
{

const int positiveButtonRetcode = -113;
const int negativeButtonRetcode = -114;


ScrollGridYesNoViewController::ScrollGridYesNoViewController() : BViewController(view_controller::vcIDKeyValueVC)
{
    init();
}

ScrollGridYesNoViewController::~ScrollGridYesNoViewController()
{
}

void ScrollGridYesNoViewController::init()
{
	generic::ScrollGridYesNoView *gridView = new generic::ScrollGridYesNoView();
    view = gridView;

    gridView->setYesBttnRetcode(VC_EVT_RET_YES);
	gridView->setNoBttnRetcode(VC_EVT_RET_NO);
	
	//gridView->setPositiveButtonCaption("Yes");
	//gridView->setNegativeButtonCaption("No");

    addView("main", view);
    setActiveViewByName("main");
}

void ScrollGridYesNoViewController::addKeyValue(const std::string &key, const std::string &value)
{
	((generic::ScrollGridYesNoView *)view)->addKeyValue(key, value);
}

void ScrollGridYesNoViewController::setTitle(const std::string &title)
{
	view->setTitle(title);
}

void ScrollGridYesNoViewController::setHeader(const std::string &header)
{
    view->setHeader(header);
}


void ScrollGridYesNoViewController::setPositiveCaption(const std::string &pos)
{
	((generic::ScrollGridYesNoView *)view)->setPositiveButtonCaption(pos);
}
void ScrollGridYesNoViewController::setNegativeCaption(const std::string &neg)
{
	((generic::ScrollGridYesNoView *)view)->setNegativeButtonCaption(neg);
}

int ScrollGridYesNoViewController::handleUIEvent(int retcode)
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
		case VC_EVT_RET_NEXT_PAGE_BUTTON:
			{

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

