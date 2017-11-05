/*
 * AlertMessageView.h
 *
 *  Created on: Mar 13, 2015
 *      Author: t_manojg1
 */

#ifndef ALERTMESSAGEVIEW_H_
#define ALERTMESSAGEVIEW_H_

#include <string>
#include "BaseView.h"
#include "Common4Views.h"

namespace generic {

namespace AlertMessageViewNS {
	const std::string viewHtml = "AlertMessageView.html";
	const std::string iconNameId = "icon_title";
	const std::string positiveButtonCaptionId = "bttn_positive";
	const std::string positiveButtonRetcodeId = "bttn_positive_retcode";

	const std::string negativeButtonCaptionId = "bttn_negative";
	const std::string negativeButtonRetcodeId = "bttn_negative_retcode";
	const std::string extraButtonCaptionId = "negative_or_positive_text";
	const std::string extraButtonRetcodeId = "bttn_negative_or_positive_retcode";

	const std::string extraButtonStyleId = "negative_or_positive";
	const std::string extraButtonPositiveStyle = "positive";
	const std::string extraButtonNegativeStyle = "negative";

	const std::string extraButtonSymbolId = "bttn_symbol";
    const std::string extraButtonPositiveSymbol = "o";
    const std::string extraButtonNegativeSymbol = "x";
    const std::string extraButtonAccessKeyId = "access_bttn_key";
    const std::string extraButtonPositiveAccessKey = "13";
    const std::string extraButtonNegativeAccessKey = "27";
}

/**
* This class defines AlertMessage view functionality, which will be used by the VCs to
* display AlertMessageView HTML page.
*/
class AlertMessageView: public BaseView {
public:

	/**
	 * class constructor
	 * Constructor calls the init()
	 */
	AlertMessageView();

	/**
	 * class constructor
	 * @param[in,out] id - The view id.
	 * Constructor calls the init()
	 */
	AlertMessageView(const std::string &id);

    /**
     * class destructor
     */
	virtual ~AlertMessageView();


	void setIconType(IconType iconType);

    /**
     * This function set the html variable displaying the positive button text
     * @param[in] caption - string
     */
	void setPositiveButtonCaption(const std::string &caption);

    /**
     * This function set the html variable return code the positive button
     * @param[in] retcode - The result of the dialog
     */
	void setPositiveButtonRetcode(int retcode);

    /**
     * This function set the html variable displaying the negative button text
     * @param[in] caption - string
     */
	void setNegativeButtonCaption(const std::string &caption);

    /**
     * This function set the html variable return code the negative button
     * @param[in] retcode - The result of the dialog
     */
	void setNegativeButtonRetcode(int retcode);

    /**
     * This function set the html variable displaying the extra button text
     * @param[in] caption - string
     */
	void setExtraButtonCaption(const std::string &caption);

    /**
     * This function set the html variable return code the extra button
     * @param[in] retcode - The result of the dialog
     */
	void setExtraButtonRetcode(int retcode);

    /**
     * This function set the html variables depending on the button style
     * @param[in] style - ButtonStyle
     */
	void setExtraButtonStyle(ButtonStyle style);
private:
	/**
	 * @brief the main place for basic view initialization
	 */
	void init();

};

}

#endif /* ALERTMESSAGEVIEW_H_ */
