/*
 * ScrollableImageView.h
 *
 *  Created on: Jul 24, 2018
 *      Author: Hisham Zaher
 */

#ifndef SRC_FRAMEWORK_PRESENTATION_VIEWS_SCROLLABLEIMAGEVIEW_H_
#define SRC_FRAMEWORK_PRESENTATION_VIEWS_SCROLLABLEIMAGEVIEW_H_

#include "AlertMessageView.h"

namespace generic {
namespace ScrollableImageViewNS {
	const std::string viewHtml = "scrollableImageView.html";
	const std::string imagepath = "img_path";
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
class ScrollableImageView: public BaseView {
public:
	ScrollableImageView();
	virtual ~ScrollableImageView();
	void Setimage(std::string aImage);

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


	void init();
};

} /* namespace generic */

#endif /* SRC_FRAMEWORK_PRESENTATION_VIEWS_SCROLLABLEIMAGEVIEW_H_ */
