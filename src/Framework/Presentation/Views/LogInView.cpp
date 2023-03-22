//#include <typeinfo>
#include "LogInView.h"
#include "Framework\Core\Utilities\string_utils.h"

#include <log/liblog.h>
#include <html/gui.h>

namespace presentationLogin
{

//using namespace LogInViewNS;

namespace LogInViewNS
{
const std::string HTML = "LogInView.html";
}

	const std::string LogInView::VAR_INPUT_TYPE = "input_type";
	const std::string LogInView::VAR_INPUT_NAME = "input_name";
	const std::string LogInView::VAR_INPUT_SIZE = "input_size";
	const std::string LogInView::VAR_INPUT_PRECISION = "input_precision";
	const std::string LogInView::VAR_INPUT_PREFIX = "input_prefix";
    const std::string LogInView::VAR_INPUT_MAX_LENGTH = "input_maxlength";
    const std::string LogInView::VAR_INPUT_MIN_LENGTH = "input_minlength";
    const std::string LogInView::VAR_INPUT_ALLOWED_CHARS = "input_allowed_chars";
    const std::string LogInView::VAR_INPUT_PLACEHOLDER = "input_placeholder";
    const std::string LogInView::VAR_INPUT_MASK = "input_mask";
    const std::string LogInView::VAR_POSITIVE_BUTTON_NAME = "bttn_positive";
    const std::string LogInView::VAR_POSITIVE_BUTTON_RETCODE = "bttn_positive_retcode";
    const std::string LogInView::VAR_NEGATIVE_BUTTON_NAME = "bttn_negative";
    const std::string LogInView::VAR_NEGATIVE_BUTTON_RETCODE = "bttn_negative_retcode";
    const std::string LogInView::VAR_BACK_BUTTON_RETCODE = "bttn_back_retcode";
    const std::string LogInView::VAR_CLEAR_BUTTON_RETCODE = "bttn_clear_retcode";
    const std::string LogInView::VAR_CANCEL_BUTTON_RETCODE = "bttn_cancel_retcode";
    const std::string LogInView::VAR_INPUT_RETCODE = "input_retcode";
    const std::string LogInView::INPUT_VALUE_NAME = "input";
    const std::string LogInView::VAR_SETTING_BUTTON_RETCODE="bttn_setting_retcode";

	const std::string LogInView::VAR_INPUT_TYPE_2 = "input_type_2";
	const std::string LogInView::VAR_INPUT_NAME_2 = "input_name_2";
	const std::string LogInView::VAR_INPUT_SIZE_2 = "input_size_2";
	const std::string LogInView::VAR_INPUT_PRECISION_2 = "input_precision_2";
	const std::string LogInView::VAR_INPUT_PREFIX_2 = "input_prefix_2";
    const std::string LogInView::VAR_INPUT_MAX_LENGTH_2 = "input_maxlength_2";
    const std::string LogInView::VAR_INPUT_MIN_LENGTH_2 = "input_minlength_2";
    const std::string LogInView::VAR_INPUT_ALLOWED_CHARS_2 = "input_allowed_chars_2";
    const std::string LogInView::VAR_INPUT_PLACEHOLDER_2 = "input_placeholder_2";
    const std::string LogInView::VAR_INPUT_MASK_2 = "input_mask_2";
    const std::string LogInView::VAR_POSITIVE_BUTTON_NAME_2 = "bttn_positive_2";
    const std::string LogInView::VAR_POSITIVE_BUTTON_RETCODE_2 = "bttn_positive_retcode_2";
    const std::string LogInView::VAR_NEGATIVE_BUTTON_NAME_2 = "bttn_negative_2";
    const std::string LogInView::VAR_NEGATIVE_BUTTON_RETCODE_2 = "bttn_negative_retcode_2";
    const std::string LogInView::VAR_BACK_BUTTON_RETCODE_2 = "bttn_back_retcode_2";
    const std::string LogInView::VAR_CLEAR_BUTTON_RETCODE_2 = "bttn_clear_retcode_2";
    const std::string LogInView::VAR_CANCEL_BUTTON_RETCODE_2 = "bttn_cancel_retcode_2";
    const std::string LogInView::VAR_INPUT_RETCODE_2 = "input_retcode_2";
    const std::string LogInView::INPUT_VALUE_NAME_2 = "input_2";
    const std::string LogInView::VAR_VALUE1 = "ID_VAL1";
    const std::string LogInView::VAR_VALUE2 = "ID_VAL2";
    const std::string LogInView::VAR_ALIGNMENT = "align" ;

    LogInView::LogInView()
    {
        viewInit();
    }

    LogInView::LogInView(const std::string &id)
    :BaseView(id, "")
    {
        viewInit();
    }

    LogInView::~LogInView()
    {
    	;
    }

    void LogInView::viewInit()
    {
        facingType = BaseView::getGlobalFacing();
       // _style = INPUT_VIEW_STYLE_GENERAL;
        pickHtml();
        setHtmlVariables(VAR_INPUT_TYPE, "text");
        setHtmlVariables(VAR_INPUT_NAME, INPUT_VALUE_NAME);

        setHtmlVariables(VAR_INPUT_TYPE_2, "password");
		setHtmlVariables(VAR_INPUT_NAME_2, INPUT_VALUE_NAME_2);
//        kvVector.clear();
    }

    void LogInView::setFacing(generic::FacingType facingType)
    {
            this->facingType = facingType;
            pickHtml();
    }

    void LogInView::pickHtml() {
    	BaseView::htmlSourceFileName = LogInViewNS::HTML;
    }

    void LogInView::setPlaceholder(const std::string &placeholder)
    {
        setHtmlVariables(VAR_INPUT_PLACEHOLDER, placeholder);
    }

    void LogInView::setPlaceholder_2(const std::string &placeholder)
	{
		setHtmlVariables(VAR_INPUT_PLACEHOLDER_2, placeholder);
	}


    void LogInView::setCancelButtonRetcode(int retcode)
    {
        setHtmlVariables(VAR_CANCEL_BUTTON_RETCODE, retcode);
    }

    void LogInView::setBackButtonRetcode(int retcode)
    {
        setHtmlVariables(VAR_BACK_BUTTON_RETCODE, retcode);
    }

    void LogInView::setClearButtonRetcode(int retcode)
    {
        setHtmlVariables(VAR_CLEAR_BUTTON_RETCODE, retcode);
    }

    void LogInView::setPositiveButtonCaption(const std::string &caption)
    {
        setHtmlVariables(VAR_POSITIVE_BUTTON_NAME, caption);
    }

    void LogInView::setPositiveButtonRetcode(int retcode)
    {
        setHtmlVariables(VAR_POSITIVE_BUTTON_RETCODE, retcode);
        setHtmlVariables(VAR_INPUT_RETCODE, retcode);

        setHtmlVariables(VAR_INPUT_RETCODE_2, retcode);
    }

    void LogInView::setNegativeButtonCaption(const std::string &caption)
	{
		setHtmlVariables(VAR_NEGATIVE_BUTTON_NAME, caption);
	}

	void LogInView::setNegativeButtonRetcode(int retcode)
	{
		setHtmlVariables(VAR_NEGATIVE_BUTTON_RETCODE, retcode);
	}

	void LogInView::setSettingButtRetCode(int retcode){
		setHtmlVariables(VAR_SETTING_BUTTON_RETCODE, retcode);
	}

	void LogInView::setExtraButtonCaption(const std::string &caption)
	{

	}

	void LogInView::setExtraButtonRetcode(int retcode)
	{

	}

//
    void LogInView::setInputSize(int size)
    {
        setHtmlVariables(VAR_INPUT_SIZE, size);
    }

    void LogInView::setInputPrefix(const std::string &prefix)
    {
    	setHtmlVariables(VAR_INPUT_PREFIX, prefix);
    }

    std::string LogInView::getDataStr()
    {
        return recievedValues[INPUT_VALUE_NAME];
    }

    void LogInView::clearData()
    {
        setHtmlVariables(INPUT_VALUE_NAME, "");
    }

    void LogInView::setDataStr(const std::string &str)
    {
        setHtmlVariables(INPUT_VALUE_NAME, str);
    }


    void LogInView::setInputDataType(INPUT_ALLOWED_DATA_TYPES type)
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
            setMinSize(4);
            setMaxSize(6);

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


    void LogInView::setMaxSize(int inpSize)
    {
        setHtmlVariables(VAR_INPUT_MAX_LENGTH, inpSize);
    }
    void LogInView::setMinSize(int inpSize)
    {
        setHtmlVariables(VAR_INPUT_MIN_LENGTH, inpSize);
    }

    void LogInView::setInputPrecision(int precision)
    {
        setHtmlVariables(VAR_INPUT_PRECISION, precision);
    }



    ////////////
    void LogInView::setInputSize_2(int size)
    {
        setHtmlVariables(VAR_INPUT_SIZE_2, size);
    }

    void LogInView::setInputPrefix_2(const std::string &prefix)
    {
    	setHtmlVariables(VAR_INPUT_PREFIX_2, prefix);
    }

    std::string LogInView::getDataStr_2()
    {
        return recievedValues[INPUT_VALUE_NAME_2];
    }

    void LogInView::clearData_2()
    {
        setHtmlVariables(INPUT_VALUE_NAME_2, "");
    }

    void LogInView::setDataStr_2(const std::string &str)
    {
        setHtmlVariables(INPUT_VALUE_NAME_2, str);
    }


    void LogInView::setInputDataType_2(INPUT_ALLOWED_DATA_TYPES type)
    {
        if (type == INPUT_NUMBERS)
        {
            values[INPUT_VALUE_NAME_2] = "";
            values[VAR_INPUT_ALLOWED_CHARS_2] = "0123456789";
            values[VAR_INPUT_TYPE_2] = "text"; // number can't be empty so no placeholder will be shown but '0'
            vfigui::uiSetPropertyString(vfigui::UI_PROP_THOUSANDS_SEPARATOR, "");
        }
        if (type == INPUT_PURE_NUMBERS)
        {
            values[INPUT_VALUE_NAME_2] = "";
            values[VAR_INPUT_ALLOWED_CHARS_2] = "0123456789";
            values[VAR_INPUT_TYPE_2] = "number"; // number can't be empty so no placeholder will be shown but '0'
            values[VAR_INPUT_PRECISION_2] = "0";
            vfigui::uiSetPropertyString(vfigui::UI_PROP_THOUSANDS_SEPARATOR, "");
        }
        else if (type == INPUT_PASSWORD_NUMBERS)
        {
            values[VAR_INPUT_ALLOWED_CHARS_2] = "0123456789";
            values[VAR_INPUT_TYPE_2] = "password";
            setMinSize_2(4);
            setMaxSize_2(6);
        }
        else if (type == INPUT_PIN)
        {
            values[VAR_INPUT_ALLOWED_CHARS_2] = "0123456789";

            // TODO
            // This has to be changed to pin as pin type is not
            // working so putting password
            values[VAR_INPUT_TYPE_2] = "pin";
        }
        else if (type == INPUT_STRING)
        {
            values[VAR_INPUT_TYPE_2] = "text";
        }
        else if (type == INPUT_IP)
        {
            vfigui::uiSetPropertyString(vfigui::UI_PROP_THOUSANDS_SEPARATOR, "");
            values[VAR_INPUT_TYPE_2] = "text";
            values[VAR_INPUT_ALLOWED_CHARS_2] = "0123456789.";
            values[VAR_INPUT_PRECISION_2] = "0";
            setMaxSize(15);
        }
        else if (type == INPUT_PHONE_NO)
        {
            vfigui::uiSetPropertyString(vfigui::UI_PROP_THOUSANDS_SEPARATOR, "");
            values[VAR_INPUT_TYPE_2] = "text";
            values[VAR_INPUT_ALLOWED_CHARS_2] = "0123456789*#";
            values[VAR_INPUT_PRECISION_2] = "0";
        }
        else if (type == INPUT_AMOUNT)
        {
            vfigui::uiSetPropertyString(vfigui::UI_PROP_THOUSANDS_SEPARATOR, "");
            vfigui::uiSetPropertyString(vfigui::UI_PROP_DECIMAL_SEPARATOR, ".");
            setInputPrecision(2);
            values[VAR_INPUT_ALLOWED_CHARS_2] = "0123456789";
            values[VAR_INPUT_TYPE_2] = "number";
        }
        else if (type == INPUT_ALPHA_NUM) // Allow only alpha numbers, no special characters.
        {
            values[INPUT_VALUE_NAME_2] = "";
            values[VAR_INPUT_ALLOWED_CHARS_2] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnoprqstuvwxyz";
            values[VAR_INPUT_TYPE_2] = "text";
            vfigui::uiSetPropertyString(vfigui::UI_PROP_THOUSANDS_SEPARATOR, "");
        }
        else if (type == INPUT_MASK)
        {
            values[INPUT_VALUE_NAME_2] = "";
            values[VAR_INPUT_TYPE_2] = "mask";
            values[VAR_INPUT_ALLOWED_CHARS_2] = "0123456789";
        }
        else if (type == INPUT_ALL)
		   {
			   values[INPUT_VALUE_NAME_2] = "";
			   values[VAR_INPUT_ALLOWED_CHARS_2] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnoprqstuvwxyz./!@#$%^&*()\\";
			   values[VAR_INPUT_TYPE_2] = "text";
			   vfigui::uiSetPropertyString(vfigui::UI_PROP_THOUSANDS_SEPARATOR, "");
		   }
    }


    void LogInView::setMaxSize_2(int inpSize)
    {
        setHtmlVariables(VAR_INPUT_MAX_LENGTH_2, inpSize);
    }
    void LogInView::setMinSize_2(int inpSize)
    {
        setHtmlVariables(VAR_INPUT_MIN_LENGTH_2, inpSize);
    }

    void LogInView::setInputPrecision_2(int precision)
    {
        setHtmlVariables(VAR_INPUT_PRECISION_2, precision);
    }

	void LogInView::handleSingleCharClear()
	{
		std::string str = getDataStr();
		if(!str.empty())
		{
			str = utility::stripLastChar(str);
			setDataStr(str);
		}

	}

	void LogInView::handleSingleCharClear_2()
	{
		std::string str = getDataStr_2();
		if(!str.empty())
		{
			str = utility::stripLastChar(str);
			setDataStr_2(str);
		}

	}

void LogInView::setValues(const std::string &value1,const std::string value2, const std::string alignment ){
	setHtmlVariables(VAR_VALUE1, value1);
	setHtmlVariables(VAR_VALUE2, value2);
	setHtmlVariables(VAR_ALIGNMENT, alignment);
}
}
