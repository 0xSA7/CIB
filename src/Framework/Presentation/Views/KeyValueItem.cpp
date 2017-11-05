/*
 * KeyValueItem.cpp
 *
 *  Created on: Jul 9, 2014
 *      Author: gssdev
 */

#include "KeyValueItem.h"

namespace generic
{

using namespace KeyValueItemNS;

KeyValueItem::KeyValueItem()
{
    ValueAlignment = LEFT_ALIGNMENT;
}

KeyValueItem::KeyValueItem(const std::string &key, const std::string &value, Alignment valueAlignment)
{
    this->KeyId = LeftTextKey;
    this->Key = key;
    this->ValueId = RightTextKey;
    this->Value = value;
    this->ValueAlignment = valueAlignment;
}

KeyValueItem::~KeyValueItem()
{
    // TODO Auto-generated destructor stub
}

utility::StringsMap KeyValueItem::toMap()
{
    utility::StringsMap map;
    map[KeyId] = Key;
    map[ValueId] = Value;

    if (ValueAlignment == RIGHT_ALIGNMENT)
    {
        map[RightTextAlignmentKey] = RightAlignment;
    }
    else
    {
        map[RightTextAlignmentKey] = LeftAlignment;
    }

    return map;
}

}
