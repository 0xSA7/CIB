/*
 * ScrollGridView.h
 *
 *  Created on: Mar 13, 2015
 *      Author: t_manojg1
 */

#ifndef SCROLLABLEGRIDVIEW_H_
#define SCROLLABLEGRIDVIEW_H_

#include <string>
#include "BaseView.h"
#include "Common4Views.h"

namespace generic {


namespace ScrollableGridViewNS {
    const std::string nextPageButtonRetcodeId = "bttn_down_retcode";
    const std::string prevPageButtonRetcodeId = "bttn_up_retcode";
    const std::string viewHtml = "ScrollGridView.html";
}

/**
* This class defines ScrollGrid view functionality, which will be used by the VCs to
* display ScrollGridView HTML page.
*/
class ScrollGridView: public BaseView {
public:

	/**
	 * class constructor
	 * Constructor calls the init()
	 */
    ScrollGridView();

	/**
	 * class constructor
	 * @param[in,out] id - The view id.
	 * Constructor calls the init()
	 */
    ScrollGridView(const std::string &id);


	/**
	 * class destructor
	 */
    virtual ~ScrollGridView();

    /**
     * This function set the html variable return code to the next page button
     * @param[in] retcode - The result of the dialog
     */
    void setNextPageRetcode(int retcode);

    /**
     * This function set the html variable return code to the previous page button
     * @param[in] retcode - The result of the dialog
     */
    void setPrevPageRetcode(int retcode);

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
    void init();
    void prepareKeyValueSet();
    StringPairList keyValueList;
};

}

#endif /* SCROLLABLEGRIDVIEW_H_ */
