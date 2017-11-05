/*
 * GridView.h
 *
 *  Created on: Mar 13, 2015
 *      Author: t_manojg1
 */

#ifndef GRIDVIEW_H_
#define GRIDVIEW_H_

#include <string>
#include "BaseView.h"
#include "Common4Views.h"

namespace generic {


namespace GridViewNS {
    const std::string viewHtml = "GridView.html";
}

/**
* This class defines Grid view functionality, which will be used by the VCs to
* display GridView HTML page.
*/

class GridView: public BaseView {
public:

	/**
	 * class constructor
	 * Constructor calls the init()
	 */
    GridView();

	/**
	 * class constructor
	 * @param[in,out] id - The view id.
	 * Constructor calls the init()
	 */
    GridView(const std::string &id);

    /**
     * class destructor
     */
    virtual ~GridView();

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

#endif /* GRIDVIEW_H_ */
