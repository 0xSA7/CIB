//#include <typeinfo>
#include "IdleView.h"
#include "Framework\Core\Utilities\string_utils.h"

#include <log/liblog.h>
#include <html/gui.h>

namespace presentation
{

namespace IdleViewNS
{
    const std::string HTML = "IdleView.html";                      // 4
}
using namespace IdleViewNS;

    const std::string IdleView::VAR_POSITIVE_BUTTON_NAME = "bttn_positive";
    const std::string IdleView::VAR_POSITIVE_BUTTON_RETCODE = "bttn_positive_retcode";
    const std::string IdleView::VAR_NEGATIVE_BUTTON_NAME = "bttn_negative";
    const std::string IdleView::VAR_NEGATIVE_BUTTON_RETCODE = "bttn_negative_retcode";
    const std::string IdleView::VAR_BACK_BUTTON_RETCODE = "bttn_back_retcode";
    const std::string IdleView::VAR_CLEAR_BUTTON_RETCODE = "bttn_clear_retcode";
    const std::string IdleView::VAR_CANCEL_BUTTON_RETCODE = "bttn_cancel_retcode";
    const std::string IdleView::VAR_INPUT_NAME = "input_name";
    const std::string IdleView::VAR_INPUT_TYPE = "input_type";
    const std::string IdleView::VAR_INPUT_SIZE = "input_size";
    const std::string IdleView::VAR_INPUT_PRECISION = "input_precision";
    const std::string IdleView::VAR_INPUT_PREFIX = "input_prefix";
    const std::string IdleView::VAR_INPUT_ALLOWED_CHARS = "input_allowed_chars";
    const std::string IdleView::VAR_INPUT_MAX_LENGTH = "input_maxlength";
    const std::string IdleView::VAR_INPUT_MIN_LENGTH = "input_minlength";
    const std::string IdleView::VAR_INPUT_RETCODE = "input_retcode";
    const std::string IdleView::INPUT_VALUE_NAME = "input";
    const std::string IdleView::VAR_INPUT_KV_ITEMS = "key_value_items";
    const std::string IdleView::VAR_INPUT_PLACEHOLDER = "input_placeholder";
    const std::string IdleView::VAR_INPUT_MASK = "input_mask";

    IdleView::IdleView()
    {
        viewInit();
    }

    IdleView::IdleView(const std::string &id)
    :BaseView(id, "")
    {
        viewInit();
    }

    IdleView::~IdleView()
    {
//        while(!kvVector.empty())
//        {
//            utility::IConvertableToMap* obj = kvVector.back();
//            kvVector.pop_back();
//            delete obj;
//        }
    }

    void IdleView::viewInit()
    {
    	pickHtml();
        setHtmlVariables(VAR_INPUT_TYPE, "text");
        setHtmlVariables(VAR_INPUT_NAME, INPUT_VALUE_NAME);
//        kvVector.clear();
    }

    void IdleView::pickHtml() {
    	BaseView::htmlSourceFileName = IdleViewNS::HTML;
    }

    void IdleView::show()
    {
//        stringifyKeyValItems();
        BaseView::show();
    }

    void IdleView::refresh()
    {
//        stringifyKeyValItems();
        BaseView::refresh();
    }

    void IdleView::setPlaceholder(const std::string &placeholder)
    {
        setHtmlVariables(VAR_INPUT_PLACEHOLDER, placeholder);
    }

    void IdleView::setMask(const std::string &mask)
    {
        setHtmlVariables(VAR_INPUT_MASK, mask);
    }

    void IdleView::setCancelButtonRetcode(int retcode)
    {
        setHtmlVariables(VAR_CANCEL_BUTTON_RETCODE, retcode);
    }

    void IdleView::setBackButtonRetcode(int retcode)
    {
        setHtmlVariables(VAR_BACK_BUTTON_RETCODE, retcode);
    }

    void IdleView::setClearButtonRetcode(int retcode)
    {
        setHtmlVariables(VAR_CLEAR_BUTTON_RETCODE, retcode);
    }

    void IdleView::setPositiveButtonCaption(const std::string &caption)
    {
        setHtmlVariables(VAR_POSITIVE_BUTTON_NAME, caption);
    }

    void IdleView::setPositiveButtonRetcode(int retcode)
    {
        setHtmlVariables(VAR_POSITIVE_BUTTON_RETCODE, retcode);
        setHtmlVariables(VAR_INPUT_RETCODE, retcode);
    }

    void IdleView::setNegativeButtonCaption(const std::string &caption)
    {
        setHtmlVariables(VAR_NEGATIVE_BUTTON_NAME, caption);
    }

    void IdleView::setNegativeButtonRetcode(int retcode)
    {
        setHtmlVariables(VAR_NEGATIVE_BUTTON_RETCODE, retcode);
    }

    void IdleView::setExtraButtonCaption(const std::string &caption)
    {

    }

    void IdleView::setExtraButtonRetcode(int retcode)
    {

    }
//
    std::string IdleView::getDataStr()
    {
        return recievedValues[INPUT_VALUE_NAME];
    }

    void IdleView::clearData()
    {
        setHtmlVariables(INPUT_VALUE_NAME, "");
    }

    void IdleView::setDataStr(const std::string &str)
    {
        setHtmlVariables(INPUT_VALUE_NAME, str);
    }

    void IdleView::setInputDataType(IDLE_ALLOWED_DATA_TYPES type)
    {
        if (type == IDLE_NUMBERS)
        {
            values[INPUT_VALUE_NAME] = "";
            values[VAR_INPUT_ALLOWED_CHARS] = "0123456789";
            values[VAR_INPUT_TYPE] = "text"; // number can't be empty so no placeholder will be shown but '0'
            vfigui::uiSetPropertyString(vfigui::UI_PROP_THOUSANDS_SEPARATOR, "");
        }
        if (type == IDLE_PURE_NUMBERS)
        {
            values[INPUT_VALUE_NAME] = "";
            values[VAR_INPUT_ALLOWED_CHARS] = "0123456789";
            values[VAR_INPUT_TYPE] = "number"; // number can't be empty so no placeholder will be shown but '0'
            values[VAR_INPUT_PRECISION] = "0";
            vfigui::uiSetPropertyString(vfigui::UI_PROP_THOUSANDS_SEPARATOR, "");
        }
        else if (type == IDLE_PASSWORD_NUMBERS)
        {
            values[VAR_INPUT_ALLOWED_CHARS] = "0123456789";
            values[VAR_INPUT_TYPE] = "password";
        }
        else if (type == IDLE_PIN)
        {
            values[VAR_INPUT_ALLOWED_CHARS] = "0123456789";

            // TODO
            // This has to be changed to pin as pin type is not
            // working so putting password
            values[VAR_INPUT_TYPE] = "pin";
        }
        else if (type == IDLE_STRING)
        {
            values[VAR_INPUT_TYPE] = "text";
        }
        else if (type == IDLE_IP)
        {
            vfigui::uiSetPropertyString(vfigui::UI_PROP_THOUSANDS_SEPARATOR, "");
            values[VAR_INPUT_TYPE] = "text";
            values[VAR_INPUT_ALLOWED_CHARS] = "0123456789.";
            values[VAR_INPUT_PRECISION] = "0";
            setMaxSize(15);
        }
        else if (type == IDLE_PHONE_NO)
        {
            vfigui::uiSetPropertyString(vfigui::UI_PROP_THOUSANDS_SEPARATOR, "");
            values[VAR_INPUT_TYPE] = "text";
            values[VAR_INPUT_ALLOWED_CHARS] = "0123456789*#";
            values[VAR_INPUT_PRECISION] = "0";
        }
        else if (type == IDLE_AMOUNT)
        {
            vfigui::uiSetPropertyString(vfigui::UI_PROP_THOUSANDS_SEPARATOR, "");
            vfigui::uiSetPropertyString(vfigui::UI_PROP_DECIMAL_SEPARATOR, ".");
            setInputPrecision(2);
            values[VAR_INPUT_ALLOWED_CHARS] = "0123456789";
            values[VAR_INPUT_TYPE] = "number";
        }
        else if (type == IDLE_ALPHA_NUM) // Allow only alpha numbers, no special characters.
        {
            values[INPUT_VALUE_NAME] = "";
            values[VAR_INPUT_ALLOWED_CHARS] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnoprqstuvwxyz";
            values[VAR_INPUT_TYPE] = "text";
            vfigui::uiSetPropertyString(vfigui::UI_PROP_THOUSANDS_SEPARATOR, "");
        }
        else if (type == IDLE_MASK)
        {
            values[INPUT_VALUE_NAME] = "";
            values[VAR_INPUT_TYPE] = "mask";
            values[VAR_INPUT_ALLOWED_CHARS] = "0123456789";
        }
    }

    void IdleView::setInputSize(int size)
    {
        setHtmlVariables(VAR_INPUT_SIZE, size);
    }

    void IdleView::setMinSize(int inpSize)
    {
        setHtmlVariables(VAR_INPUT_MIN_LENGTH, inpSize);
    }

    void IdleView::setMaxSize(int inpSize)
    {
        setHtmlVariables(VAR_INPUT_MAX_LENGTH, inpSize);
    }

    void IdleView::setInputPrecision(int precision)
    {
        setHtmlVariables(VAR_INPUT_PRECISION, precision);
    }

    void IdleView::handleSingleCharClear(BaseView *view)
    {
    	presentation::IdleView *pView = (dynamic_cast<presentation::IdleView*> (view));
        if (pView != NULL)
        {
            std::string str = pView->getDataStr();
            str = utility::stripLastChar(str);
            pView->setDataStr(str);
        }
    }

    void IdleView::setInputPrefix(const std::string &prefix)
    {
        setHtmlVariables(VAR_INPUT_PREFIX, prefix);
    }


}
