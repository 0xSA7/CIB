//#include <typeinfo>
#include "TextInputView.h"
#include "Framework\Core\Utilities\string_utils.h"

#include <log/liblog.h>
#include <html/gui.h>

namespace presentation
{

//using namespace TextInputViewNS;

namespace TextInputViewNS
{
const std::string HTML = "TextInputView.html";
}

	const std::string TextInputView::VAR_INPUT_TYPE = "input_type";
	const std::string TextInputView::VAR_INPUT_NAME = "input_name";
	const std::string TextInputView::VAR_INPUT_SIZE = "input_size";
	const std::string TextInputView::VAR_INPUT_PRECISION = "input_precision";
	const std::string TextInputView::VAR_INPUT_PREFIX = "input_prefix";
    const std::string TextInputView::VAR_INPUT_MAX_LENGTH = "input_maxlength";
    const std::string TextInputView::VAR_INPUT_MIN_LENGTH = "input_minlength";
    const std::string TextInputView::VAR_INPUT_ALLOWED_CHARS = "input_allowed_chars";
    const std::string TextInputView::VAR_INPUT_PLACEHOLDER = "input_placeholder";
    const std::string TextInputView::VAR_INPUT_MASK = "input_mask";
    const std::string TextInputView::VAR_POSITIVE_BUTTON_NAME = "bttn_positive";
    const std::string TextInputView::VAR_POSITIVE_BUTTON_RETCODE = "bttn_positive_retcode";
    const std::string TextInputView::VAR_NEGATIVE_BUTTON_NAME = "bttn_negative";
    const std::string TextInputView::VAR_NEGATIVE_BUTTON_RETCODE = "bttn_negative_retcode";
    const std::string TextInputView::VAR_BACK_BUTTON_RETCODE = "bttn_back_retcode";
    const std::string TextInputView::VAR_CLEAR_BUTTON_RETCODE = "bttn_clear_retcode";
    const std::string TextInputView::VAR_CANCEL_BUTTON_RETCODE = "bttn_cancel_retcode";
    const std::string TextInputView::VAR_INPUT_RETCODE = "input_retcode";
    const std::string TextInputView::INPUT_VALUE_NAME = "input";


    TextInputView::TextInputView()
    {
        viewInit();
    }

    TextInputView::TextInputView(const std::string &id)
    :BaseView(id, "")
    {
        viewInit();
    }

    TextInputView::~TextInputView()
    {
    	;
    }

    void TextInputView::viewInit()
    {
        facingType = BaseView::getGlobalFacing();
       // _style = INPUT_VIEW_STYLE_GENERAL;
        pickHtml();
        setHtmlVariables(VAR_INPUT_TYPE, "text");
        setHtmlVariables(VAR_INPUT_NAME, INPUT_VALUE_NAME);
//        kvVector.clear();
    }

    void TextInputView::setFacing(generic::FacingType facingType)
    {
            this->facingType = facingType;
            pickHtml();
    }

    void TextInputView::pickHtml() {
    	BaseView::htmlSourceFileName = TextInputViewNS::HTML;
    }

    void TextInputView::setPlaceholder(const std::string &placeholder)
    {
        setHtmlVariables(VAR_INPUT_PLACEHOLDER, placeholder);
    }


    void TextInputView::setCancelButtonRetcode(int retcode)
    {
        setHtmlVariables(VAR_CANCEL_BUTTON_RETCODE, retcode);
    }

    void TextInputView::setBackButtonRetcode(int retcode)
    {
        setHtmlVariables(VAR_BACK_BUTTON_RETCODE, retcode);
    }

    void TextInputView::setClearButtonRetcode(int retcode)
    {
        setHtmlVariables(VAR_CLEAR_BUTTON_RETCODE, retcode);
    }

    void TextInputView::setPositiveButtonCaption(const std::string &caption)
    {
        setHtmlVariables(VAR_POSITIVE_BUTTON_NAME, caption);
    }

    void TextInputView::setPositiveButtonRetcode(int retcode)
    {
        setHtmlVariables(VAR_POSITIVE_BUTTON_RETCODE, retcode);
        setHtmlVariables(VAR_INPUT_RETCODE, retcode);
    }

    void TextInputView::setNegativeButtonCaption(const std::string &caption)
	{
		setHtmlVariables(VAR_NEGATIVE_BUTTON_NAME, caption);
	}

	void TextInputView::setNegativeButtonRetcode(int retcode)
	{
		setHtmlVariables(VAR_NEGATIVE_BUTTON_RETCODE, retcode);
	}

	void TextInputView::setExtraButtonCaption(const std::string &caption)
	{

	}

	void TextInputView::setExtraButtonRetcode(int retcode)
	{

	}

//
    void TextInputView::setInputSize(int size)
    {
        setHtmlVariables(VAR_INPUT_SIZE, size);
    }

    void TextInputView::setInputPrefix(const std::string &prefix)
    {
    	setHtmlVariables(VAR_INPUT_PREFIX, prefix);
    }

    std::string TextInputView::getDataStr()
    {
        return recievedValues[INPUT_VALUE_NAME];
    }

    void TextInputView::clearData()
    {
        setHtmlVariables(INPUT_VALUE_NAME, "");
    }

    void TextInputView::setDataStr(const std::string &str)
    {
        setHtmlVariables(INPUT_VALUE_NAME, str);
    }


    void TextInputView::setInputDataType(INPUT_ALLOWED_DATA_TYPES type)
    {
        if (type == INPUT_NUMBERS)
        {
            values[INPUT_VALUE_NAME] = "";
            values[VAR_INPUT_ALLOWED_CHARS] = "0123456789";
            values[VAR_INPUT_TYPE] = "text"; // number can't be empty so no placeholder will be shown but '0'
            vfigui::uiSetPropertyString(vfigui::UI_PROP_THOUSANDS_SEPARATOR, "");
        }
        if (type == INPUT_PURE_NUMBERS)
        {
            values[INPUT_VALUE_NAME] = "";
            values[VAR_INPUT_ALLOWED_CHARS] = "0123456789";
            values[VAR_INPUT_TYPE] = "number"; // number can't be empty so no placeholder will be shown but '0'
            values[VAR_INPUT_PRECISION] = "0";
            vfigui::uiSetPropertyString(vfigui::UI_PROP_THOUSANDS_SEPARATOR, "");
        }
        else if (type == INPUT_PASSWORD_NUMBERS)
        {
            values[VAR_INPUT_ALLOWED_CHARS] = "0123456789";
            values[VAR_INPUT_TYPE] = "password";
        }
        else if (type == INPUT_PIN)
        {
            values[VAR_INPUT_ALLOWED_CHARS] = "0123456789";

            // TODO
            // This has to be changed to pin as pin type is not
            // working so putting password
            values[VAR_INPUT_TYPE] = "pin";
        }
        else if (type == INPUT_STRING)
        {
            values[VAR_INPUT_TYPE] = "text";
        }
        else if (type == INPUT_IP)
        {
            vfigui::uiSetPropertyString(vfigui::UI_PROP_THOUSANDS_SEPARATOR, "");
            values[VAR_INPUT_TYPE] = "text";
            values[VAR_INPUT_ALLOWED_CHARS] = "0123456789.";
            values[VAR_INPUT_PRECISION] = "0";
            setMaxSize(15);
        }
        else if (type == INPUT_PHONE_NO)
        {
            vfigui::uiSetPropertyString(vfigui::UI_PROP_THOUSANDS_SEPARATOR, "");
            values[VAR_INPUT_TYPE] = "text";
            values[VAR_INPUT_ALLOWED_CHARS] = "0123456789*#";
            values[VAR_INPUT_PRECISION] = "0";
        }
        else if (type == INPUT_AMOUNT)
        {
            vfigui::uiSetPropertyString(vfigui::UI_PROP_THOUSANDS_SEPARATOR, "");
            vfigui::uiSetPropertyString(vfigui::UI_PROP_DECIMAL_SEPARATOR, ".");
            setInputPrecision(2);
            values[VAR_INPUT_ALLOWED_CHARS] = "0123456789";
            values[VAR_INPUT_TYPE] = "number";
        }
        else if (type == INPUT_ALPHA_NUM) // Allow only alpha numbers, no special characters.
        {
            values[INPUT_VALUE_NAME] = "";
            values[VAR_INPUT_ALLOWED_CHARS] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnoprqstuvwxyz";
            values[VAR_INPUT_TYPE] = "text";
            vfigui::uiSetPropertyString(vfigui::UI_PROP_THOUSANDS_SEPARATOR, "");
        }
        else if (type == INPUT_MASK)
        {
            values[INPUT_VALUE_NAME] = "";
            values[VAR_INPUT_TYPE] = "mask";
            values[VAR_INPUT_ALLOWED_CHARS] = "0123456789";
        }
        else if (type == INPUT_ALL)
		   {
			   values[INPUT_VALUE_NAME] = "";
			   values[VAR_INPUT_ALLOWED_CHARS] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnoprqstuvwxyz./!@#$%^&*()\\";
			   values[VAR_INPUT_TYPE] = "text";
			   vfigui::uiSetPropertyString(vfigui::UI_PROP_THOUSANDS_SEPARATOR, "");
		   }
    }


    void TextInputView::setMaxSize(int inpSize)
    {
        setHtmlVariables(VAR_INPUT_MAX_LENGTH, inpSize);
    }

    void TextInputView::setInputPrecision(int precision)
    {
        setHtmlVariables(VAR_INPUT_PRECISION, precision);
    }

	void TextInputView::handleSingleCharClear()
	{
		std::string str = getDataStr();
		if(!str.empty())
		{
			str = utility::stripLastChar(str);
			setDataStr(str);
		}

	}


}
