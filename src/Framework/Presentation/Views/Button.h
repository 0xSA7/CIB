/*
 * Button.h
 *
 *  Created on: Jun 17, 2014
 *      Author: gssdev
 */

#ifndef BUTTON_H_
#define BUTTON_H_

#include <string>
#include "Framework\Core\Utilities\JsonPacker.h"

namespace generic {

/**
* This class defines Button functionality, which will be used by the VCs to
* display relevant HTML page.
*/
class Button : public utility::IConvertableToMap {
public:
	/**
	 * class constructor
	 * Constructor calls the init()
	 */
    Button();

    /**
     * class destructor
     */
    virtual ~Button();

    /**
     * This function allows the user to add a button
     * @param[in] caption - string representing the caption
     * @param[in] retcode - integer representing the result of the dialog
     */
    Button(const std::string &caption, int retcode);

    virtual utility::StringsMap toMap();

    std::string Caption;
    int Retcode;
};

}

#endif /* BUTTON_H_ */
