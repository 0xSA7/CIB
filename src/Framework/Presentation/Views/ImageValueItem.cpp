/*
 * ImageValueItem.cpp
 *
 *  Created on: Jul 8, 2014
 *      Author: Alex Paniutin
 */

#include "ImageValueItem.h"

namespace generic
{

using namespace ImageValueItemNS;

ImageValueItem::ImageValueItem()
{

}

ImageValueItem::ImageValueItem(const std::string &image, std::string &value)
{
    this->Image = image;
    this->Value = value;
}

ImageValueItem::~ImageValueItem()
{
    // TODO Auto-generated destructor stub
}

utility::StringsMap ImageValueItem::toMap()
{
    utility::StringsMap map;
    map[ImageKey] = Image;
    map[ValueKey] = Value;
    map[ImagePathKey] = "";

    return map;
}

}
