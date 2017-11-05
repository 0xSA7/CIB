/*
 * SingleValueItem.h
 *
 *  Created on: Jul 9, 2014
 *      Author: gssdev
 */

#ifndef SINGLEVALUEITEM_H_
#define SINGLEVALUEITEM_H_

#include "Framework\Core\Utilities\JsonPacker.h"
#include <string>
#include "Framework\Presentation\Views\Common4Views.h"

namespace generic
{

namespace SingleValueItemNS
{
    const std::string DefValueId = "value";
	const std::string ImagePathKey = "img_path";
}

class SingleValueItem : public utility::IConvertableToMap
{
public:
    SingleValueItem();
    SingleValueItem(const std::string &value);
    SingleValueItem(const std::string &valueId, const std::string &value);
    virtual ~SingleValueItem();

    virtual utility::StringsMap toMap();

    std::string ValueId;
    std::string Value;
};

}

#endif /* SINGLEVALUEITEM_H_ */
