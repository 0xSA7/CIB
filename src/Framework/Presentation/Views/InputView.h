/*
 * This class defines the basic functionality for the Input View.
 * The input view can support multiple type of HTMLs based on the style provided
 * as input.
 */

#ifndef _INPUTVIEW_H_
#define _INPUTVIEW_H_

#include <string>
#include <vector>

#include "BaseView.h"
#include "Common4Views.h"

//#include "KeyValueItem.h"

//#include "utility/JsonPacker.h"

namespace generic
{
enum INPUT_VIEW_STYLES
{
                                        //
    INPUT_VIEW_STYLE_UNDEFINED,
    INPUT_VIEW_STYLE_KEY_VALUE,         // 1
    INPUT_VIEW_STYLE_PIN,               // 36   22
    INPUT_VIEW_STYLE_IDLE,              // 4
    INPUT_VIEW_STYLE_PASSWORD,
    INPUT_VIEW_STYLE_MAX
};

enum INPUT_ALLOWED_DATA_TYPES
{
    // Allowed types of chars
    INPUT_NUMBERS,  // this will allow you to have empty string with a placeholder. but will accept 01
    INPUT_PURE_NUMBERS,  // this will have 0 always as a def value but wont allow you to enter 01 and will not be able to show placeholder
    INPUT_PASSWORD_NUMBERS,
    INPUT_PIN,
    INPUT_STRING,
    INPUT_IP,
    INPUT_PHONE_NO,
    INPUT_AMOUNT,
    INPUT_ALPHA_NUM,
    INPUT_MASK
};

namespace InputViewNS
{
    const std::string ScrKeyValue = "ExtraMsgInput.html";     // 1
    const std::string ScrGeneral = "GeneralInput.html";
    const std::string ScrIdle = "Idle.html";                      // 4
    const std::string ScrPin = "PinInput.html";                   // 22
    const std::string ScrPassword = "Password.html";
}
class InputView : public BaseView
    {
    public:
        InputView();
        InputView(const std::string &id);
        virtual ~InputView();

        virtual void show();
        virtual void refresh();

        void setStyle(INPUT_VIEW_STYLES style);
        void setFacing(FacingType facingType);

        void setPlaceholder(const std::string &placeholder);
        void setMask(const std::string &mask);

        void setCancelButtonRetcode(int retcode);
        void setBackButtonRetcode(int retcode);
        void setClearButtonRetcode(int retcode);

        void setPositiveButtonCaption(const std::string &caption);
        void setPositiveButtonRetcode(int retcode);

        void setNegativeButtonCaption(const std::string &caption);
        void setNegativeButtonRetcode(int retcode);

        void setExtraButtonCaption(const std::string &caption);
        void setExtraButtonRetcode(int retcode);

        std::string getDataStr();
        void clearData();
        void setDataStr(const std::string &str);
        void setInputDataType(INPUT_ALLOWED_DATA_TYPES type);
        void setInputSize(int size);
        void setMinSize(int inpSize);
        void setMaxSize(int inpSize);
        void setInputPrecision(int precision);
        void setInputPrefix(const std::string &prefix);
//
//        void addKeyValue(const std::string &key, const std::string &value);
//
//        static std::string getBackBttnName();
        static void handleSingleCharClear(BaseView *view);


    protected:
        INPUT_VIEW_STYLES _style;
        FacingType facingType;
        void setHtmlFileName();

    private:
        static const std::string VAR_HEADER_TITLE;
        static const std::string VAR_BODY_HEADER;
        static const std::string VAR_BODY_MESSAGE;
        static const std::string VAR_POSITIVE_BUTTON_NAME;
        static const std::string VAR_POSITIVE_BUTTON_RETCODE;
        static const std::string VAR_NEGATIVE_BUTTON_NAME;
        static const std::string VAR_NEGATIVE_BUTTON_RETCODE;
        static const std::string VAR_BACK_BUTTON_RETCODE;
        static const std::string VAR_CANCEL_BUTTON_RETCODE;
        static const std::string VAR_CLEAR_BUTTON_RETCODE;
        static const std::string VAR_INPUT_NAME;
        static const std::string VAR_INPUT_TYPE;
        static const std::string VAR_INPUT_SIZE;
        static const std::string VAR_INPUT_ALLOWED_CHARS;
        static const std::string INPUT_VALUE_NAME;
        static const std::string VAR_INPUT_PRECISION;
        static const std::string VAR_INPUT_PREFIX;
        static const std::string VAR_INPUT_MAX_LENGTH;
        static const std::string VAR_INPUT_MIN_LENGTH;
        static const std::string VAR_INPUT_RETCODE;
        static const std::string VAR_INPUT_KV_ITEMS;
        static const std::string VAR_INPUT_PLACEHOLDER;
        static const std::string VAR_INPUT_MASK;

//        std::vector<utility::IConvertableToMap*> kvVector;

        void viewInit();

//        void stringifyKeyValItems();
    };
}
#endif /* _INPUTVIEW_H_ */
