/*
 * AlertImageView.h
 *
 *  Created on: Mar 13, 2015
 *      Author: t_manojg1
 */

#ifndef ALERTIMAGEVIEW_H_
#define ALERTIMAGEVIEW_H_

#include <string>
#include "BaseView.h"
#include "Common4Views.h"

namespace generic {
/**
* This class defines AlertImage view functionality, which will be used by the VCs to
* display AlertImageView HTML page.
*/
class AlertImageView: public BaseView {
public:
	/**
	 * class constructor
	 * Constructor calls the init()
	 */
    AlertImageView();

	/**
	 * class constructor
	 * @param[in,out] id - The view id.
	 * Constructor calls the init()
	 */
    AlertImageView(const std::string &id);

    /**
     * class destructor
     */
    virtual ~AlertImageView();

    /**
     * This function allows the user to add key/value pairs
     * @param[in] key - string representing the key
     * @param[in] value - string representing value
     */
    void addKeyValue(const std::string &key, const std::string &value);

    /**
     * This function allows the user to update existing key/value pairs
     * @param[in] key - string representing the key
     * @param[in] value - string representing value
     */
    void UpdateKeyValue(const std::string &key, const std::string &value);

    /**
     * This function allows the user to clears the key/value pairs
     */
    void clearKeyValues();

    /**
     * This function set the html variables depending on the button style
     * @param[in] style - ButtonStyle
     */
    void setExtraButtonStyle(generic::ButtonStyle style);

    /**
     * This function set the html variable displaying the button text
     * @param[in] caption - string
     */
    void setExtraButtonCaption(const std::string &caption);

    /**
     * This function set the html variable return code to the extra button
     * @param[in] retcode - The result of the dialog
     */
    void setExtraButtonRetcode(int retcode);

    /**
     * This function set the html variable return code to the positive button
     * @param[in] retcode - The result of the dialog
     */
	void setPositiveButtonRetcode(int retcode);

protected:

    virtual void preparePage();

private:
    /**
     * @brief the main place for basic view initialization
     */
    void init();

    void addKeyValue(const StringPair &pair);
    StringPairList keyValueList;
    void setKeyValues(const StringPairList &srcList);
    void prepareImageValueSet();
};

}

#endif /* ALERTIMAGEVIEW_H_ */
