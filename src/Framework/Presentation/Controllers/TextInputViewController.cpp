
#include "TextInputViewController.h"

#include <log/liblog.h>
#include <html/gui_error.h>
#include <html/gui.h>
#include "Framework\Presentation\UI\Translation.h"
#include "Framework\Presentation\UI\UIDefines.h"
#include "Framework\Core\Events\BaseEvents.h"
#include "Framework\Presentation\Views\TextInputView.h"

#include <unistd.h>

namespace generic
{

const int positiveButtonRetcode = -113;
const int negativeButtonRetcode = -114;


TextInputViewController::TextInputViewController() : BViewController(view_controller::vcIDDataEntry)
{
    init();
}

void TextInputViewController::init()
{
	presentation::TextInputView *textView = new presentation::TextInputView();
    view = textView;

    textView->setPositiveButtonRetcode(VC_EVT_RET_YES);
	textView->setCancelButtonRetcode(VC_EVT_RET_CANCEL);
	
	textView->setPositiveButtonCaption("OK");
	textView->setClearButtonRetcode(VC_EVT_RET_CLEAR);

    addView("main", view);
    setActiveViewByName("main");
}

TextInputViewController::~TextInputViewController()
{
}

void TextInputViewController::setTitle(const std::string &title)
{
	view->setTitle(title);
}

void TextInputViewController::setHeader(const std::string &header)
{
    view->setHeader(header);
}


int TextInputViewController::handleUIEvent(int retcode)
{
	DBGF_TRACE("TextInputViewController:handleUIEvent = [%d]", retcode);

    int returnVal = ContinueExecution;

    switch (retcode)
    {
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
		case VC_EVT_RET_YES: //positiveButtonRetcode
			{
				DBGF_TRACE("handleUIEvent: Positive button has been pressed");

				presentation::TextInputView *tv = (presentation::TextInputView *)view;
				m_strData = tv->getDataStr();

				setReturnType(VC_EVT_RET_YES);
				returnVal = TerminateExecution;
			}
			break;
		case VC_EVT_RET_CANCEL:
			{
				DBGF_TRACE("handleUIEvent: Negative button has been pressed");
				setReturnType(VC_EVT_RET_NO);
				returnVal = TerminateExecution;
			}
 
			break;

		default:
		{
			DBGF_TRACE("handleUIEvent unexpected retcode. refreshing... %d", retcode);
			scheduleRefreshView();
			break;
		}
	
    }

    return returnVal;
}

int TextInputViewController::handleTimerEvent(long timerId)
{
    DBGF_TRACE("received a timer event. handle %ld", timerId);

    return ContinueExecution;
}

}

