/*
 * This class defines the basic functionality for the Input View.
 * The input view can support multiple type of HTMLs based on the style provided
 * as input.
 */

#ifndef _LOGOVIEW_H_
#define _LOGOVIEW_H_

#include <string>
#include <vector>

#include "BaseView.h"
#include "Common4Views.h"

//#include "KeyValueItem.h"

//#include "utility/JsonPacker.h"

namespace presentation
{
//enum IDLE_VIEW_STYLES
//{
//    INPUT_VIEW_STYLE_UNDEFINED,
//    INPUT_VIEW_STYLE_IDLE,              // 4
//};

enum IDLE_ALLOWED_DATA_TYPES
{
    // Allowed types of chars
    IDLE_NUMBERS,  // this will allow you to have empty string with a placeholder. but will accept 01
    IDLE_PURE_NUMBERS,  // this will have 0 always as a def value but wont allow you to enter 01 and will not be able to show placeholder
    IDLE_PASSWORD_NUMBERS,
    IDLE_PIN,
    IDLE_STRING,
    IDLE_IP,
    IDLE_PHONE_NO,
    IDLE_AMOUNT,
    IDLE_ALPHA_NUM,
    IDLE_MASK
};

/**
* This class defines idle view functionality, which will be used by the VCs to
* display IdleView HTML page.
*/
class LogoView : public BaseView
    {
    public:

	/**
	 * class constructor
	 * Constructor calls the init()
	 */
	LogoView();

	/**
	 * class constructor
	 * @param[in,out] id - The view id.
	 * Constructor calls the init()
	 */
	LogoView(const std::string &id);

	/**
	 * class destructor
	 */
	virtual ~LogoView();

	virtual void show();
	virtual void refresh();

    /**
     * 	Sets the placeholder in the input box of the View HTML
     * 	@param[in] placeholder as string
     */
	void setPlaceholder(const std::string &placeholder);

    /**
     * 	Sets the mask for the input in the View HTML
     * 	@param[in] mask as string
     */
	void setMask(const std::string &mask);

    /**
     * This function set the html variable return code to the cancel button
     * @param[in] retcode - The result of the dialog
     */
	void setCancelButtonRetcode(int retcode);

    /**
     * This function set the html variable return code to the back button
     * @param[in] retcode - The result of the dialog
     */
	void setBackButtonRetcode(int retcode);

    /**
     * This function set the html variable return code to the clear button
     * @param[in] retcode - The result of the dialog
     */
	void setClearButtonRetcode(int retcode);

    /**
     * This function set the html variable displaying the positive button text
     * @param[in] caption - string
     */
	void setPositiveButtonCaption(const std::string &caption);
	void setMenuButtonCaption(const std::string &caption);
    /**
     * This function set the html variable return code to the positive button
     * @param[in] retcode - The result of the dialog
     */
	void setPositiveButtonRetcode(int retcode);

	void setMenuButtonRetcode(int retcode);
	void setConfigurationButtonRetcode(int retcode);
	void setQRButtonRetcode(int retcode);
	void setWorkingButtonRetcode(int retcode);
	void setSelectAPPButtonRetcode(int retcode);
	void setCurrentIPButtonRetcode(int retcode); //--EMAD--131220--
	void setQrMenuButtonRetcode(int retcode); //--EMAD--131220--
    void setQrMenuButtonName(std::string caption);//--EMAD--131220--

    /**
     * This function set the html variable displaying the negative button text
     * @param[in] caption - string
     */
	void setNegativeButtonCaption(const std::string &caption);

    /**
     * This function set the html variable return code to the negative button
     * @param[in] retcode - The result of the dialog
     */
	void setNegativeButtonRetcode(int retcode);

    /**
     * This function set the html variable displaying the extra button text
     * @param[in] caption - string
     */
	void setExtraButtonCaption(const std::string &caption);

    /**
     * This function set the html variable return code to the extra button
     * @param[in] retcode - The result of the dialog
     */
	void setExtraButtonRetcode(int retcode);

    /**
     * This function gets the data from the view
     */
	std::string getDataStr();

    /**
     * This function clears the data from the view
     */
	void clearData();

	void setAppName(std::string aAppName);

    /**
     * This function sets the data in the HTML
     *
     */
	void setDataStr(const std::string &str);

    /**
     *      Sets the data type of input in the View HTML
     *      @param[in] type as IDLE_ALLOWED_DATA_TYPES
     */
	void setInputDataType(IDLE_ALLOWED_DATA_TYPES type);

    /**
     *      Sets the size of input in the View HTML
     *      @param[in] size as integer
     */
	void setInputSize(int size);

    /**
     *      Sets the minimum size of input in the View HTML
     *      @param[in] inpSize as integer
     */
	void setMinSize(int inpSize);


    /**
     *      Sets the maximum size of input in the View HTML
     *      @param[in] inpSize as integer
     */
	void setMaxSize(int inpSize);

    /**
     *      Sets the precision of input in the View HTML
     *      @param[in] precision as integer
     */
	void setInputPrecision(int precision);

    /**
     *      Sets the prefix of input in the View HTML
     *      @param[in] prefix as integer
     */
	void setInputPrefix(const std::string &prefix);

	static void handleSingleCharClear(BaseView *view);

	void setIdleData();
	void setSIMData(std::string s);
	void setCurrentDate(std::string s);
	void setSIMSignal(std::string s);

protected:
	void pickHtml();

    static void statusbar_callback(void *data, int region_id, std::map<std::string,std::string> &values);
private:
	static const std::string VAR_HEADER_TITLE;
	static const std::string VAR_BODY_HEADER;
	static const std::string VAR_BODY_MESSAGE;
	static const std::string VAR_POSITIVE_BUTTON_NAME;
	static const std::string VAR_POSITIVE_BUTTON_RETCODE;
	static const std::string VAR_MENU_BUTTON_NAME;
	static const std::string VAR_MENU_BUTTON_RETCODE;
	static const std::string VAR_CONFIGURATION_BUTTON_RETCODE;
	static const std::string VAR_QR_BUTTON_RETCODE;
	static const std::string VAR_QR_Menu_BUTTON_RETCODE;
	static const std::string VAR_QR_Menu_DISPNAME_RETCODE;
	static const std::string VAR_SELECTAPP_BUTTON_RETCODE;
	static const std::string VAR_WORKING_BUTTON_RETCODE;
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
	static const std::string VAR_OPERATOR_NAME;
	static const std::string VAR_CURRENT_DATE;
	static const std::string VAR_SIM_SIGNAL;
	static const std::string VAR_DISPNAME_OVERFLOW;
	static const std::string VAR_DISPNAME;
	static const std::string VAR_CURRENT_IP_BUTTON_RETCODE;

//        std::vector<utility::IConvertableToMap*> kvVector;

	void viewInit();

//        void stringifyKeyValItems();
};
}
#endif /* _LOGOVIEW_H_ */
