//#include <typeinfo>
#include "TextInputGridView.h"
#include "Framework\Core\Utilities\string_utils.h"

#include <log/liblog.h>
#include <html/gui.h>

namespace presentation
{

namespace TextInputGridViewNS
{
const std::string HTML = "TextInputGridView.html";
}

    const std::string TextInputGridView::VAR_POSITIVE_BUTTON_NAME = "bttn_positive";
    const std::string TextInputGridView::VAR_POSITIVE_BUTTON_RETCODE = "bttn_positive_retcode";
    const std::string TextInputGridView::VAR_NEGATIVE_BUTTON_NAME = "bttn_negative";
    const std::string TextInputGridView::VAR_NEGATIVE_BUTTON_RETCODE = "bttn_negative_retcode";
    const std::string TextInputGridView::VAR_BACK_BUTTON_RETCODE = "bttn_back_retcode";
    const std::string TextInputGridView::VAR_CLEAR_BUTTON_RETCODE = "bttn_clear_retcode";
    const std::string TextInputGridView::VAR_CANCEL_BUTTON_RETCODE = "bttn_cancel_retcode";
    const std::string TextInputGridView::VAR_INPUT_NAME = "input_name";
    const std::string TextInputGridView::VAR_INPUT_TYPE = "input_type";
    const std::string TextInputGridView::VAR_INPUT_SIZE = "input_size";
    const std::string TextInputGridView::VAR_INPUT_PRECISION = "input_precision";
    const std::string TextInputGridView::VAR_INPUT_PREFIX = "input_prefix";
    const std::string TextInputGridView::VAR_INPUT_ALLOWED_CHARS = "input_allowed_chars";
    const std::string TextInputGridView::VAR_INPUT_MAX_LENGTH = "input_maxlength";
    const std::string TextInputGridView::VAR_INPUT_MIN_LENGTH = "input_minlength";
    const std::string TextInputGridView::VAR_INPUT_RETCODE = "input_retcode";
    const std::string TextInputGridView::INPUT_VALUE_NAME = "input";
    const std::string TextInputGridView::VAR_INPUT_KV_ITEMS = "key_value_items";
    const std::string TextInputGridView::VAR_INPUT_PLACEHOLDER = "input_placeholder";
    const std::string TextInputGridView::VAR_INPUT_MASK = "input_mask";

    TextInputGridView::TextInputGridView() {
        viewInit();
    }

    TextInputGridView::TextInputGridView(const std::string &id)
    :BaseView(id, "") {

        viewInit();
    }

    TextInputGridView::~TextInputGridView() {
    	;
    }

    void TextInputGridView::viewInit() {
        //facingType = BaseView::getGlobalFacing();
        pickHtml();
        setHtmlVariables(VAR_INPUT_TYPE, "text");
        setHtmlVariables(VAR_INPUT_NAME, INPUT_VALUE_NAME);
//        kvVector.clear();
    }

    void TextInputGridView::pickHtml() {
        	BaseView::htmlSourceFileName = TextInputGridViewNS::HTML;
    }

    void TextInputGridView::setInputDataType(TEXT_INPUT_GRID_VIEW_ALLOWED_DATA_TYPES type) {
            if (type == GRID_INPUT_NUMBERS) {
                values[INPUT_VALUE_NAME] = "";
                values[VAR_INPUT_ALLOWED_CHARS] = "0123456789";
                values[VAR_INPUT_TYPE] = "text"; // number can't be empty so no placeholder will be shown but '0'
                vfigui::uiSetPropertyString(vfigui::UI_PROP_THOUSANDS_SEPARATOR, "");
            }
            if (type == GRID_INPUT_PURE_NUMBERS) {
                values[INPUT_VALUE_NAME] = "";
                values[VAR_INPUT_ALLOWED_CHARS] = "0123456789";
                values[VAR_INPUT_TYPE] = "number"; // number can't be empty so no placeholder will be shown but '0'
                values[VAR_INPUT_PRECISION] = "0";
                vfigui::uiSetPropertyString(vfigui::UI_PROP_THOUSANDS_SEPARATOR, "");
            }
            else if (type == GRID_INPUT_PASSWORD_NUMBERS) {
                values[VAR_INPUT_ALLOWED_CHARS] = "0123456789";
                values[VAR_INPUT_TYPE] = "password";
            }
            else if (type == GRID_INPUT_PIN) {
                values[VAR_INPUT_ALLOWED_CHARS] = "0123456789";

                // TODO
                // This has to be changed to pin as pin type is not
                // working so putting password
                values[VAR_INPUT_TYPE] = "pin";
            }
            else if (type == GRID_INPUT_STRING) {
                values[VAR_INPUT_TYPE] = "text";
            }
            else if (type == GRID_INPUT_IP) {
                vfigui::uiSetPropertyString(vfigui::UI_PROP_THOUSANDS_SEPARATOR, "");
                values[VAR_INPUT_TYPE] = "text";
                values[VAR_INPUT_ALLOWED_CHARS] = "0123456789.";
                values[VAR_INPUT_PRECISION] = "0";
                setMaxSize(15);
            }
            else if (type == GRID_INPUT_PHONE_NO) {
                vfigui::uiSetPropertyString(vfigui::UI_PROP_THOUSANDS_SEPARATOR, "");
                values[VAR_INPUT_TYPE] = "text";
                values[VAR_INPUT_ALLOWED_CHARS] = "0123456789*#";
                values[VAR_INPUT_PRECISION] = "0";
            }
            else if (type == GRID_INPUT_AMOUNT) {
                vfigui::uiSetPropertyString(vfigui::UI_PROP_THOUSANDS_SEPARATOR, "");
                vfigui::uiSetPropertyString(vfigui::UI_PROP_DECIMAL_SEPARATOR, ".");
                values[VAR_INPUT_ALLOWED_CHARS] = "0123456789";
                values[VAR_INPUT_TYPE] = "number";
            }
            else if (type == GRID_INPUT_ALPHA_NUM) { // Allow only alpha numbers, no special characters.
                values[INPUT_VALUE_NAME] = "";
                values[VAR_INPUT_ALLOWED_CHARS] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnoprqstuvwxyz";
                values[VAR_INPUT_TYPE] = "text";
                vfigui::uiSetPropertyString(vfigui::UI_PROP_THOUSANDS_SEPARATOR, "");
            }
            else if (type == GRID_INPUT_MASK) {
                values[INPUT_VALUE_NAME] = "";
                values[VAR_INPUT_TYPE] = "mask";
                values[VAR_INPUT_ALLOWED_CHARS] = "0123456789";
            }
        }

    void TextInputGridView::setMaxSize(int inpSize) {
        setHtmlVariables(VAR_INPUT_MAX_LENGTH, inpSize);
    }





    void TextInputGridView::setPositiveButtonCaption(const std::string &caption) {
    	setHtmlVariables(VAR_POSITIVE_BUTTON_NAME, caption);
    }

    void TextInputGridView::setPositiveButtonRetcode(int retcode) {
		setHtmlVariables(VAR_POSITIVE_BUTTON_RETCODE, retcode);
		setHtmlVariables(VAR_INPUT_RETCODE, retcode);
    }

    void TextInputGridView::setNegativeButtonCaption(const std::string &caption) {
    	setHtmlVariables(VAR_NEGATIVE_BUTTON_NAME, caption);
    }

    void TextInputGridView::setNegativeButtonRetcode(int retcode) {
    	setHtmlVariables(VAR_NEGATIVE_BUTTON_RETCODE, retcode);
    }


    void TextInputGridView::setCancelButtonRetcode(int retcode) {
        setHtmlVariables(VAR_CANCEL_BUTTON_RETCODE, retcode);
    }

    void TextInputGridView::setBackButtonRetcode(int retcode) {
        setHtmlVariables(VAR_BACK_BUTTON_RETCODE, retcode);
    }

    void TextInputGridView::setClearButtonRetcode(int retcode) {
        setHtmlVariables(VAR_CLEAR_BUTTON_RETCODE, retcode);
    }

    void TextInputGridView::setExtraButtonCaption(const std::string &caption) {

    }

    void TextInputGridView::setExtraButtonRetcode(int retcode) {

    }
//
    std::string TextInputGridView::getDataStr() {
        return recievedValues[INPUT_VALUE_NAME];
    }

    void TextInputGridView::clearData() {
        setHtmlVariables(INPUT_VALUE_NAME, "");
    }

    void TextInputGridView::setDataStr(const std::string &str) {
        setHtmlVariables(INPUT_VALUE_NAME, str);
    }

}
