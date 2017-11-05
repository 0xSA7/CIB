/*
 * KeyValueItem.h
 *
 *  Created on: Jul 9, 2014
 *      Author: gssdev
 */

#ifndef KEYVALUEITEM_H_
#define KEYVALUEITEM_H_

#include "Framework\Core\Utilities\JsonPacker.h"
#include <string>
#include "Common4Views.h"

namespace generic
{

namespace KeyValueItemNS
{
    const std::string LeftTextKey = "left_text";
    const std::string RightTextKey = "right_text";
    const std::string RightTextAlignmentKey = "text_align";

    const std::string RightAlignment = "right";
    const std::string LeftAlignment = "left";
}

/**
* This class defines KeyValueItem functionality, which will be used by the VCs to
* display relevant HTML page.
*/
class KeyValueItem : public utility::IConvertableToMap
{
public:
	/**
	 * class constructor
	 */
    KeyValueItem();
    KeyValueItem(const std::string &key, const std::string &value, Alignment valueAlignment);

	/**
	 * class destructor
	 */
    virtual ~KeyValueItem();

    virtual utility::StringsMap toMap();

    std::string KeyId;
    std::string Key;
    std::string ValueId;
    std::string Value;
    Alignment ValueAlignment;
};

}

#endif /* KEYVALUEITEM_H_ */
