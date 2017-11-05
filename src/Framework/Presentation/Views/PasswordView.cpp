#include "PasswordView.h"
#include "Framework\Core\Utilities\string_utils.h"

#include <log/liblog.h>
#include <html/gui.h>

namespace presentation
{

using namespace PasswordViewNS;

	const std::string PasswordView::VAR_BACK_BUTTON_RETCODE = "bttn_back_retcode";
    const std::string PasswordView::VAR_INPUT_TYPE = "input_type";
    const std::string PasswordView::VAR_INPUT_NAME = "input_name";
    const std::string PasswordView::VAR_INPUT_SIZE = "input_size";
    const std::string PasswordView::VAR_INPUT_MAX_LENGTH = "input_maxlength";
    const std::string PasswordView::VAR_INPUT_ALLOWED_CHARS = "input_allowed_chars";
    const std::string PasswordView::VAR_INPUT_PRECISION = "input_precision";
    const std::string PasswordView::VAR_INPUT_MASK = "input_mask";
    const std::string PasswordView::VAR_INPUT_PLACEHOLDER = "input_placeholder";
    const std::string PasswordView::VAR_INPUT_RETCODE = "input_retcode";
    const std::string PasswordView::VAR_INPUT_PREFIX = "input_prefix";
    const std::string PasswordView::VAR_CLEAR_BUTTON_RETCODE = "bttn_clear_retcode";
    const std::string PasswordView::VAR_POSITIVE_BUTTON_NAME = "bttn_positive";
    const std::string PasswordView::VAR_POSITIVE_BUTTON_RETCODE = "bttn_positive_retcode";
    const std::string PasswordView::VAR_NEGATIVE_BUTTON_NAME = "bttn_negative";
    const std::string PasswordView::VAR_NEGATIVE_BUTTON_RETCODE = "bttn_negative_retcode";
    const std::string PasswordView::VAR_CANCEL_BUTTON_RETCODE = "bttn_cancel_retcode";
    const std::string PasswordView::INPUT_VALUE_NAME = "input";

    PasswordView::PasswordView()
    {
        viewInit();
    }

    PasswordView::PasswordView(const std::string &id)
    :BaseView(id, "")
    {
        viewInit();
    }

    PasswordView::~PasswordView()
    {
    	;
    }

    void PasswordView::viewInit()
    {
    	pickHtml();
        setHtmlVariables(VAR_INPUT_TYPE, "text");
        setHtmlVariables(VAR_INPUT_NAME, INPUT_VALUE_NAME);
//        kvVector.clear();
    }

    void PasswordView::pickHtml() {
    	BaseView::htmlSourceFileName = PasswordViewNS::HTML;
    }


    void PasswordView::show()
    {
        BaseView::show();
    }

    void PasswordView::refresh()
    {
        BaseView::refresh();
    }

    void PasswordView::setPlaceholder(const std::string &placeholder)
    {
        setHtmlVariables(VAR_INPUT_PLACEHOLDER, placeholder);
    }

    void PasswordView::setMask(const std::string &mask)
    {
        setHtmlVariables(VAR_INPUT_MASK, mask);
    }


    void PasswordView::setCancelButtonRetcode(int retcode)
    {
        setHtmlVariables(VAR_CANCEL_BUTTON_RETCODE, retcode);
    }

    void PasswordView::setBackButtonRetcode(int retcode)
    {
        setHtmlVariables(VAR_BACK_BUTTON_RETCODE, retcode);
    }

    void PasswordView::setClearButtonRetcode(int retcode)
    {
        setHtmlVariables(VAR_CLEAR_BUTTON_RETCODE, retcode);
    }

    void PasswordView::setPositiveButtonCaption(const std::string &caption)
    {
        setHtmlVariables(VAR_POSITIVE_BUTTON_NAME, caption);
    }

    void PasswordView::setPositiveButtonRetcode(int retcode)
    {
        setHtmlVariables(VAR_POSITIVE_BUTTON_RETCODE, retcode);
        setHtmlVariables(VAR_INPUT_RETCODE, retcode);
    }

    void PasswordView::setNegativeButtonCaption(const std::string &caption)
    {
        setHtmlVariables(VAR_NEGATIVE_BUTTON_NAME, caption);
    }

    void PasswordView::setNegativeButtonRetcode(int retcode)
    {
        setHtmlVariables(VAR_NEGATIVE_BUTTON_RETCODE, retcode);
    }

    void PasswordView::setExtraButtonCaption(const std::string &caption)
    {

    }

    void PasswordView::setExtraButtonRetcode(int retcode)
    {

    }
//
    std::string PasswordView::getDataStr()
    {
        return values[INPUT_VALUE_NAME];
    }

    void PasswordView::clearData()
    {
        setHtmlVariables(INPUT_VALUE_NAME, "");
    }

    void PasswordView::setDataStr(const std::string &str)
    {
        setHtmlVariables(INPUT_VALUE_NAME, str);
    }

    void PasswordView::setInputDataType(PASSWORD_ALLOWED_DATA_TYPES type)
    {
        if (type == PASSWORD_PURE_NUMBERS)
        {
            values[INPUT_VALUE_NAME] = "";
            values[VAR_INPUT_ALLOWED_CHARS] = "0123456789";
            values[VAR_INPUT_TYPE] = "number"; // number can't be empty so no placeholder will be shown but '0'
            values[VAR_INPUT_PRECISION] = "0";
            vfigui::uiSetPropertyString(vfigui::UI_PROP_THOUSANDS_SEPARATOR, "");
        }
        else if (type == PASSWORD_NUMBERS)
        {
            values[VAR_INPUT_ALLOWED_CHARS] = "0123456789";
            values[VAR_INPUT_TYPE] = "password";
        }
        else if (type == PASSWORD_STRING)
        {
            values[VAR_INPUT_TYPE] = "text";
        }

        else if (type == PASSWORD_ALPHA_NUM) // Allow only alpha numbers, no special characters.
        {
            values[INPUT_VALUE_NAME] = "";
            values[VAR_INPUT_ALLOWED_CHARS] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnoprqstuvwxyz";
            values[VAR_INPUT_TYPE] = "text";
            vfigui::uiSetPropertyString(vfigui::UI_PROP_THOUSANDS_SEPARATOR, "");
        }
        else if (type == PASSWORD_MASK)
        {
            values[INPUT_VALUE_NAME] = "";
            values[VAR_INPUT_TYPE] = "mask";
            values[VAR_INPUT_ALLOWED_CHARS] = "0123456789";
        }
    }

    void PasswordView::setInputSize(int size)
    {
        setHtmlVariables(VAR_INPUT_SIZE, size);
    }

    void PasswordView::setMaxSize(int inpSize)
    {
        setHtmlVariables(VAR_INPUT_MAX_LENGTH, inpSize);
    }

    void PasswordView::setInputPrecision(int precision)
    {
        setHtmlVariables(VAR_INPUT_PRECISION, precision);
    }

    void PasswordView::handleSingleCharClear(BaseView *view)
    {
        presentation::PasswordView *pView = (dynamic_cast<presentation::PasswordView*> (view));
        if (pView != NULL)
        {
            std::string str = pView->getDataStr();
            str = utility::stripLastChar(str);
            pView->setDataStr(str);
        }
    }
}
