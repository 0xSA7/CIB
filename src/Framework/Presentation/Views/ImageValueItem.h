/*
 * ImageValueItem.h
 *
 *  Created on: Jul 8, 2014
 *      Author: Alex Paniutin
 */

#ifndef IMAGEVALUEITEM_H_
#define IMAGEVALUEITEM_H_

#include "Framework\Core\Utilities\JsonPacker.h"
#include <string>

namespace generic
{

namespace ImageValueItemNS
{
    const std::string ImageKey = "img_title";
    const std::string ValueKey = "right_text";
	const std::string ImagePathKey = "img_path";
}

/**
* This class defines ImageValueItem functionality, which will be used by the VCs to
* display relevant HTML page.
*/
class ImageValueItem : public utility::IConvertableToMap
{
public:
	/**
	 * class constructor
	 * Constructor calls the init()
	 */
    ImageValueItem();
    ImageValueItem(const std::string &image, std::string &value);

    /**
     * class destructor
     */
    virtual ~ImageValueItem();

    virtual utility::StringsMap toMap();

    std::string Image;
    std::string Value;
};

}

#endif /* IMAGEVALUEITEM_H_ */
