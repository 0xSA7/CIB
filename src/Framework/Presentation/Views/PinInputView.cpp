//#include <typeinfo>
#include "PinInputView.h"
#include "Framework\Core\Utilities\string_utils.h"

#include <log/liblog.h>
#include <html/gui.h>

namespace presentation
{

namespace PinInputViewNS {
	const std::string HTML = "PinInputView.html";
}

    const std::string PinInputView::VAR_HEADER_TITLE = "extra";
    const std::string PinInputView::VAR_BODY_HEADER = "msgPIN";
    const std::string PinInputView::VAR_BODY_MESSAGE = "extra2";
    const std::string PinInputView::VAR_MIN_PIN_LENGTH = "minPinLen";
    const std::string PinInputView::VAR_MAX_PIN_LENGTH = "manPinLen";



    PinInputView::PinInputView()
    {
        viewInit();
    }

    PinInputView::PinInputView(const std::string &id)
    :BaseView(id, "")
    {
        viewInit();
    }

    PinInputView::~PinInputView()
    {
    	;
    }

    void PinInputView::viewInit() {
    	pickHtml();
//        kvVector.clear();
    }

    void PinInputView::pickHtml() {
        	BaseView::htmlSourceFileName = PinInputViewNS::HTML;
    }

    void PinInputView::setMinSize(int size)
    {
        setHtmlVariables(VAR_MIN_PIN_LENGTH, size);
    }

    void PinInputView::setMaxSize(int size)
    {
        setHtmlVariables(VAR_MIN_PIN_LENGTH, size);
    }
}
