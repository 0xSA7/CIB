/*
 * KeyValueButton.h
 *
 *  Created on: Jun 17, 2014
 *      Author: gssdev
 */

#ifndef KeyValueButton_H_
#define KeyValueButton_H_

#include <string>

#include "Framework\Core\Utilities\JsonPacker.h"
#include "Button.h"

namespace generic
{

/**
* This class defines KeyValueButton functionality, which will be used by the VCs to
* display relevant HTML page.
*/
class KeyValueButton : public Button
{
public:
	/**
	 * class constructor
	 */
    KeyValueButton();

	/**
	 * class destructor
	 */
    virtual ~KeyValueButton();

    KeyValueButton(std::string key, std::string value, int retcode);

    std::string value;
    unsigned short num_key;
    bool itemEnabled;
protected:
    virtual utility::StringsMap toMap();
};

}

#endif /* KeyValueButton_H_ */
