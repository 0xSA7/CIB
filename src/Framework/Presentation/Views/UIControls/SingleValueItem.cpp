/*
 * SingleValueItem.cpp
 *
 *  Created on: Jul 9, 2014
 *      Author: gssdev
 */

#include "SingleValueItem.h"

namespace generic
{

using namespace SingleValueItemNS;

SingleValueItem::SingleValueItem()
{

}

SingleValueItem::SingleValueItem(const std::string &value)
{
    this->ValueId = DefValueId;
    this->Value = value;
}

SingleValueItem::SingleValueItem(const std::string &valueId, const std::string &value)
{
    this->ValueId = valueId;
    this->Value = value;
}

SingleValueItem::~SingleValueItem()
{
}

utility::StringsMap SingleValueItem::toMap()
{
    utility::StringsMap map;
    map[ValueId] = Value;
    map[ImagePathKey] = "";
    return map;
}

}
