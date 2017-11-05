/*
 * AlertYesNoView.h
 *
 *  Created on: Mar 13, 2015
 *      Author: t_manojg1
 */

#ifndef ALERTYESNOVIEW_H_
#define ALERTYESNOVIEW_H_

#include <string>
#include "BaseView.h"
#include "Common4Views.h"

namespace generic {

namespace AlertYesNoViewNS {
	const std::string viewHtml = "AlertYesNoView.html";
	const std::string iconNameId = "icon_title";
	const std::string positiveButtonCaptionId = "bttn_positive";
	const std::string positiveButtonRetcodeId = "bttn_positive_retcode";

	const std::string negativeButtonCaptionId = "bttn_negative";
	const std::string negativeButtonRetcodeId = "bttn_negative_retcode";
}

/**
* This class defines AlertYesNo view functionality, which will be used by the VCs to
* display AlertYesNoView HTML page.
*/
class AlertYesNoView: public BaseView {
public:
	/**
	 * class constructor
	 * Constructor calls the init()
	 */
	AlertYesNoView();

	/**
	 * class constructor
	 * @param[in,out] id - The view id.
	 * Constructor calls the init()
	 */
	AlertYesNoView(const std::string &id);

    /**
     * class destructor
     */
	virtual ~AlertYesNoView();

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

private:
	/**
	 * @brief the main place for basic view initialization
	 */
	void init();

};

}

#endif /* ALERTYESNOVIEW_H_ */
