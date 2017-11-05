/*
 * This class defines the basic functionality for the Input View.
 * The input view can support multiple type of HTMLs based on the style provided
 * as input.
 */

#ifndef _PASSWORDVIEW_H_
#define _PASSWORDVIEW_H_

#include <string>
#include <vector>

#include "BaseView.h"
#include "Common4Views.h"

namespace presentation
{

enum PASSWORD_ALLOWED_DATA_TYPES
{
    // Allowed types of chars
    PASSWORD_PURE_NUMBERS,  // this will have 0 always as a def value but wont allow you to enter 01 and will not be able to show placeholder
    PASSWORD_NUMBERS,
    PASSWORD_STRING,
    PASSWORD_ALPHA_NUM,
    PASSWORD_MASK
};

namespace PasswordViewNS
{
    const std::string HTML = "PasswordView.html";
}
class PasswordView : public BaseView
    {
    public:
		PasswordView();
		PasswordView(const std::string &id);
        virtual ~PasswordView();

        virtual void show();
        virtual void refresh();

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
        void setInputDataType(PASSWORD_ALLOWED_DATA_TYPES type);
        void setInputSize(int size);
        void setMinSize(int inpSize);
        void setMaxSize(int inpSize);
        void setInputPrecision(int precision);

        static void handleSingleCharClear(BaseView *view);

    protected:
        void pickHtml();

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
        static const std::string VAR_INPUT_RETCODE;
        static const std::string VAR_INPUT_PLACEHOLDER;
        static const std::string VAR_INPUT_MASK;

        void viewInit();

    };
}
#endif /* _PASSWORDVIEW_H_ */
