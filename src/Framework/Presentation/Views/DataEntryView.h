/*
 * DataEntryView.h
 *
 *  Created on: Apr 8, 2014
 *      Author: Alex Paniutin
 */

#ifndef DATAENTRYVIEW_H_
#define DATAENTRYVIEW_H_

#include <string>
#include "BaseView.h"


/**
* This class defines DataEntry view functionality, which will be used by the VCs to
* display DataEntryView HTML page.
*/
class DataEntryView: public BaseView {
public:
	/**
	 * class constructor
	 * Constructor calls the init()
	 */
    DataEntryView();

	/**
	 * class constructor
	 * @param[in] id - The view id.
	 * @param[in] title - string representing the HTML title.
	 * @param[in] message - string representing the HTML message.
	 * @param[in] htmlSourceFileName - string representing the HTML source file name.
	 * Constructor calls the init()
	 */
    DataEntryView(std::string id, std::string title, std::string message,
            std::string htmlSourceFileName);


    /**
     * class destructor
     */
    virtual ~DataEntryView();


    /**
     * This function gets the data from the view
     */
	std::string getData();


    /**
     * This function sets the data in the HTML
     *
     */
	void setData(std::string data);

    /**
     *      Sets the title in the View HTML
     *      @param[in] title as string
     */
	void setTitle(const std::string &title);

    /**
     *      Sets the boby message in the View HTML
     *      @param[in] message as string
     */
	void setMessage(const std::string &message);

    /**
     *      Sets the maximum length of input in the View HTML
     *      @param[in] maxLength as string
     */
	void setMaxLength(std::string maxLength);

    /**
     *      Sets the data type of input in the View HTML
     *      @param[in] dataType as string
     */
	void setDataType(std::string dataType);

    /**
     *      Sets the precision of input in the View HTML
     *      @param[in] precision as string
     */
	void setPrecision(std::string precision);

	void setReturnAction(std::string value);

    /**
     *      Sets the allowed character list of input in the View HTML
     *      @param[in] charList as string
     */
	void setAllowedChars(std::string charList);
	virtual void refresh();

private:
	void clearData();
};

#endif /* DATAENTRYVIEW_H_ */
