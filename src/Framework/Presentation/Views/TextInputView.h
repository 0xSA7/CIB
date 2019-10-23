/*
 * This class defines the basic functionality for the Input View.
 * The input view can support multiple type of HTMLs based on the style provided
 * as input.
 */

#ifndef _TEXTINPUTVIEW_H_
#define _TEXTINPUTVIEW_H_

#include <string>
#include <vector>

#include "BaseView.h"
#include "Common4Views.h"

//#include "KeyValueItem.h"

//#include "utility/JsonPacker.h"

namespace presentation
{
enum INPUT_VIEW_STYLES
{
                                        //
    INPUT_VIEW_STYLE_UNDEFINED,
    INPUT_VIEW_STYLE_GENERAL,           // 2    3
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
    INPUT_MASK,
	INPUT_ALL
};


class TextInputView : public BaseView
    {
public:
	TextInputView();
	TextInputView(const std::string &id);
	virtual ~TextInputView();

	void setFacing(generic::FacingType facingType);
	void setPlaceholder(const std::string &placeholder);

	void setCancelButtonRetcode(int retcode);
	void setBackButtonRetcode(int retcode);
	void setClearButtonRetcode(int retcode);

	void setPositiveButtonCaption(const std::string &caption);
	void setPositiveButtonRetcode(int retcode);
    void setNegativeButtonCaption(const std::string &caption);
    void setNegativeButtonRetcode(int retcode);

    void setExtraButtonCaption(const std::string &caption);
    void setExtraButtonRetcode(int retcode);
    void setInputSize(int size);
    void setInputPrefix(const std::string &prefix);

	std::string getDataStr();
	void clearData();
	void setDataStr(const std::string &str);
	void setInputDataType(INPUT_ALLOWED_DATA_TYPES type);
	void setMaxSize(int inpSize);
	void setInputPrecision(int precision);

	void handleSingleCharClear();

protected:
	generic::FacingType facingType;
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

//        std::vector<utility::IConvertableToMap*> kvVector;

	void viewInit();

//        void stringifyKeyValItems();
};
}
#endif /* _TEXTINPUTVIEW_H_ */
