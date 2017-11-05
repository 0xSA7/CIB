//#include <typeinfo>
#include "InputView.h"
#include "Framework\Core\Utilities\string_utils.h"

#include <log/liblog.h>
#include <html/gui.h>

namespace generic
{

using namespace InputViewNS;

    const std::string InputView::VAR_POSITIVE_BUTTON_NAME = "bttn_positive";
    const std::string InputView::VAR_POSITIVE_BUTTON_RETCODE = "bttn_positive_retcode";
    const std::string InputView::VAR_NEGATIVE_BUTTON_NAME = "bttn_negative";
    const std::string InputView::VAR_NEGATIVE_BUTTON_RETCODE = "bttn_negative_retcode";
    const std::string InputView::VAR_BACK_BUTTON_RETCODE = "bttn_back_retcode";
    const std::string InputView::VAR_CLEAR_BUTTON_RETCODE = "bttn_clear_retcode";
    const std::string InputView::VAR_CANCEL_BUTTON_RETCODE = "bttn_cancel_retcode";
    const std::string InputView::VAR_INPUT_NAME = "input_name";
    const std::string InputView::VAR_INPUT_TYPE = "input_type";
    const std::string InputView::VAR_INPUT_SIZE = "input_size";
    const std::string InputView::VAR_INPUT_PRECISION = "input_precision";
    const std::string InputView::VAR_INPUT_PREFIX = "input_prefix";
    const std::string InputView::VAR_INPUT_ALLOWED_CHARS = "input_allowed_chars";
    const std::string InputView::VAR_INPUT_MAX_LENGTH = "input_maxlength";
    const std::string InputView::VAR_INPUT_MIN_LENGTH = "input_minlength";
    const std::string InputView::VAR_INPUT_RETCODE = "input_retcode";
    const std::string InputView::INPUT_VALUE_NAME = "input";
    const std::string InputView::VAR_INPUT_KV_ITEMS = "key_value_items";
    const std::string InputView::VAR_INPUT_PLACEHOLDER = "input_placeholder";
    const std::string InputView::VAR_INPUT_MASK = "input_mask";

    InputView::InputView()
    {
        viewInit();
    }

    InputView::InputView(const std::string &id)
    :BaseView(id, "")
    {
        viewInit();
    }

    InputView::~InputView()
    {
//        while(!kvVector.empty())
//        {
//            utility::IConvertableToMap* obj = kvVector.back();
//            kvVector.pop_back();
//            delete obj;
//        }
    }

    void InputView::viewInit()
    {
        facingType = BaseView::getGlobalFacing();
        _style = INPUT_VIEW_STYLE_KEY_VALUE;
        setHtmlFileName();
        setHtmlVariables(VAR_INPUT_TYPE, "text");
        setHtmlVariables(VAR_INPUT_NAME, INPUT_VALUE_NAME);
//        kvVector.clear();
    }

    void InputView::show()
    {
//        stringifyKeyValItems();
        BaseView::show();
    }

    void InputView::refresh()
    {
//        stringifyKeyValItems();
        BaseView::refresh();
    }

    void InputView::setStyle(INPUT_VIEW_STYLES style)
    {
        this->_style = style;
        setHtmlFileName();
    }

    void InputView::setFacing(FacingType facingType)
    {
        this->facingType = facingType;
        setHtmlFileName();
    }

    void InputView::setPlaceholder(const std::string &placeholder)
    {
        setHtmlVariables(VAR_INPUT_PLACEHOLDER, placeholder);
    }

    void InputView::setMask(const std::string &mask)
    {
        setHtmlVariables(VAR_INPUT_MASK, mask);
    }

    void InputView::setHtmlFileName()
    {
        switch (this->_style)
        {
            case INPUT_VIEW_STYLE_KEY_VALUE:
            {
                htmlSourceFileName = InputViewNS::ScrKeyValue;
            }
                break;

            case INPUT_VIEW_STYLE_PIN:
            {
            	htmlSourceFileName = InputViewNS::ScrPin;
            }
                break;

            case INPUT_VIEW_STYLE_IDLE:
            {
                htmlSourceFileName = InputViewNS::ScrIdle;
            }
                break;

            case INPUT_VIEW_STYLE_PASSWORD:
            {
                htmlSourceFileName = InputViewNS::ScrGeneral;
                break;
            }

            default:
                LOGF_ERROR("Wrong style specified %d", _style);
                break;
        }

        DBGF_TRACE("pickHtml: Style %d Facing %d html selected %s", _style, facingType, htmlSourceFileName.c_str());
    }

    void InputView::setCancelButtonRetcode(int retcode)
    {
        setHtmlVariables(VAR_CANCEL_BUTTON_RETCODE, retcode);
    }

    void InputView::setBackButtonRetcode(int retcode)
    {
        setHtmlVariables(VAR_BACK_BUTTON_RETCODE, retcode);
    }

    void InputView::setClearButtonRetcode(int retcode)
    {
        setHtmlVariables(VAR_CLEAR_BUTTON_RETCODE, retcode);
    }

    void InputView::setPositiveButtonCaption(const std::string &caption)
    {
        setHtmlVariables(VAR_POSITIVE_BUTTON_NAME, caption);
    }

    void InputView::setPositiveButtonRetcode(int retcode)
    {
        setHtmlVariables(VAR_POSITIVE_BUTTON_RETCODE, retcode);
        setHtmlVariables(VAR_INPUT_RETCODE, retcode);
    }

    void InputView::setNegativeButtonCaption(const std::string &caption)
    {
        setHtmlVariables(VAR_NEGATIVE_BUTTON_NAME, caption);
    }

    void InputView::setNegativeButtonRetcode(int retcode)
    {
        setHtmlVariables(VAR_NEGATIVE_BUTTON_RETCODE, retcode);
    }

    void InputView::setExtraButtonCaption(const std::string &caption)
    {

    }

    void InputView::setExtraButtonRetcode(int retcode)
    {

    }
//
    std::string InputView::getDataStr()
    {
        return recievedValues[INPUT_VALUE_NAME];
    }

    void InputView::clearData()
    {
        setHtmlVariables(INPUT_VALUE_NAME, "");
    }

    void InputView::setDataStr(const std::string &str)
    {
        setHtmlVariables(INPUT_VALUE_NAME, str);
    }

    void InputView::setInputDataType(INPUT_ALLOWED_DATA_TYPES type)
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
    }

    void InputView::setInputSize(int size)
    {
        setHtmlVariables(VAR_INPUT_SIZE, size);
    }

    void InputView::setMinSize(int inpSize)
    {
        setHtmlVariables(VAR_INPUT_MIN_LENGTH, inpSize);
    }

    void InputView::setMaxSize(int inpSize)
    {
        setHtmlVariables(VAR_INPUT_MAX_LENGTH, inpSize);
    }

    void InputView::setInputPrecision(int precision)
    {
        setHtmlVariables(VAR_INPUT_PRECISION, precision);
    }

    void InputView::handleSingleCharClear(BaseView *view)
    {
        generic::InputView *pView = (dynamic_cast<generic::InputView*> (view));
        if (pView != NULL)
        {
            std::string str = pView->getDataStr();
            str = utility::stripLastChar(str);
            pView->setDataStr(str);
        }
    }

    void InputView::setInputPrefix(const std::string &prefix)
//    {
//        setHtmlVariables(VAR_INPUT_PREFIX, prefix);
//    }
//
//    std::string InputView::getBackBttnName()
//    {
//        return VAR_BACK_BUTTON_RETCODE;
//    }
//

//
//    void InputView::stringifyKeyValItems()
//    {
//        if (_style != INPUT_VIEW_STYLE_KEY_VALUE
//            || kvVector.empty())
//        {
//            return;
//        }
//
//        std::string jsonString = utility::JsonPacker::ConvertToJson(kvVector);
//
//        this->setHtmlVariables(VAR_INPUT_KV_ITEMS, jsonString);
//    }
//
//    void InputView::addKeyValue(const std::string &key, const std::string &value)
    {
//        KeyValueItem *ptr = new KeyValueItem(key, value, generic::RIGHT_ALIGNMENT);
//        kvVector.push_back(ptr);
    }
}
