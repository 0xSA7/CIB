/*
 * GridYesNoView.h
 *
 *  Created on: Mar 13, 2015
 *      Author: t_manojg1
 */

#ifndef GRIDYESNOVIEW_H_
#define GRIDYESNOVIEW_H_

#include <string>
#include "BaseView.h"
#include "Common4Views.h"

namespace generic {


namespace GridYesNoViewNS {
    const std::string yesButtonRetcodeId = "bttn_positive_retcode";
    const std::string noButtonRetcodeId = "bttn_negative_retcode";
    const std::string viewHtml = "GridYesNoView.html";
    const std::string viewHtmlEPP = "GridYesNoViewEPP.html";
}

/**
* This class defines GridYesNo view functionality, which will be used by the VCs to
* display GridYesNoView HTML page.
*/

class GridYesNoView: public BaseView {
public:

	/**
	 * class constructor
	 * Constructor calls the init()
	 */
    //GridYesNoView();
    GridYesNoView(int layout=0);

	/**
	 * class constructor
	 * @param[in,out] id - The view id.
	 * Constructor calls the init()
	 */
    GridYesNoView(const std::string &id);

    /**
     * class destructor
     */
    virtual ~GridYesNoView();

    /**
     * This function set the html variable return code to the yes button
     * @param[in] retcode - The result of the dialog
     */
    void setYesBttnRetcode(int retcode);

    /**
     * This function set the html variable return code to the no button
     * @param[in] retcode - The result of the dialog
     */
    void setNoBttnRetcode(int retcode);

    /**
     * This function set the html variable displaying the positive button text
     * @param[in] caption - string
     */
	void setPositiveButtonCaption(const std::string &caption);

    /**
     * This function set the html variable displaying the negative button text
     * @param[in] caption - string
     */
	void setNegativeButtonCaption(const std::string &caption);

    /**
     * This function allows the user to add key/value pairs
     * @param[in] key - string representing the key
     * @param[in] value - string representing value
     */
    void addKeyValue(const std::string &key, const std::string &value);

    /**
     * This function allows the user to update key/value pairs
     * @param[in] key - string representing the key
     * @param[in] value - string representing value
     */
    void UpdateKeyValue(const std::string &key, const std::string &value);

    /** Overloaded function: Just using StringPair for pair  */
    void addKeyValue(const StringPair &pair);

    /**
     * This function allows the user to set key/value pairs
     * @param[in] srcList - StringPairList
     */
    void setKeyValues(const StringPairList &srcList);

    /**
     * This function allows the user to clears the key/value pairs
     */
    void clearKeyValues();
protected:

    virtual void preparePage();
    virtual bool isNextPageAvailable();
    virtual bool isPrevPageAvailable();

private:
    /**
     * @brief the main place for basic view initialization
     */
    void init(int layout);
    void prepareKeyValueSet();
    StringPairList keyValueList;
};

}

#endif /* GRIDYESNOVIEW_H_ */
