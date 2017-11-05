/*
 * This class defines the basic functionality for the Input View.
 * The input view can support multiple type of HTMLs based on the style provided
 * as input.
 */

#ifndef _TEXTINPUTGRIDVIEW_H_
#define _TEXTINPUTGRIDVIEW_H_

#include <string>
#include <vector>

#include "BaseView.h"
#include "Common4Views.h"

namespace presentation
{

enum TEXT_INPUT_GRID_VIEW_ALLOWED_DATA_TYPES
{
    // Allowed types of chars
    GRID_INPUT_NUMBERS,  // this will allow you to have empty string with a placeholder. but will accept 01
    GRID_INPUT_PURE_NUMBERS,  // this will have 0 always as a def value but wont allow you to enter 01 and will not be able to show placeholder
    GRID_INPUT_PASSWORD_NUMBERS,
    GRID_INPUT_PIN,
    GRID_INPUT_STRING,
    GRID_INPUT_IP,
    GRID_INPUT_PHONE_NO,
    GRID_INPUT_AMOUNT,
    GRID_INPUT_ALPHA_NUM,
    GRID_INPUT_MASK
};

class TextInputGridView : public BaseView
    {
    public:
		TextInputGridView();
		TextInputGridView(const std::string &id);
        virtual ~TextInputGridView();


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
        void setInputDataType(TEXT_INPUT_GRID_VIEW_ALLOWED_DATA_TYPES type);
        void setMaxSize(int inpSize);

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
        static const std::string VAR_INPUT_MIN_LENGTH;
        static const std::string VAR_INPUT_RETCODE;
        static const std::string VAR_INPUT_KV_ITEMS;
        static const std::string VAR_INPUT_PLACEHOLDER;
        static const std::string VAR_INPUT_MASK;


        void viewInit();
    };
}
#endif /* _TEXTINPUTGRIDVIEW_H_ */
