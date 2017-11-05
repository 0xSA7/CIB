/*
 * FlatMenuButton.cpp
 *
 *  Created on: Jun 17, 2014
 *      Author: gssdev
 */

#include "FlatMenuButton.h"
#include <log/liblog.h>

namespace generic
{

FlatMenuButton::FlatMenuButton(const std::string &caption, const std::string &itemCode, int retCode)
: XButton(caption, retCode)
{
    this->itemCode = itemCode;
}

FlatMenuButton::~FlatMenuButton()
{
}

utility::StringsMap FlatMenuButton::toMap()
{
    utility::StringsMap map = XButton::toMap();

    map["item_code"] = itemCode;

    return map;
}

/*
vfigui::JSObject FlatMenuButton::toJsonObj()
{
    vfigui::JSObject item_obj;

    DBGF_TRACE("getting a map from current object %x, code %s", this, itemCode.c_str());
    platform::PlatformDependencyOwner::getStub().sleep(1);
    utility::StringsMap objMap = toMap();

    DBGF_TRACE("processing map");
    platform::PlatformDependencyOwner::getStub().sleep(1);
    utility::StringsMap::iterator it = objMap.begin();
    while (it != objMap.end())
    {
        item_obj(it->first) = it->second;
        ++it;
    }

    return item_obj;
}
*/

std::string FlatMenuButton::getItemCode()
{
    return itemCode;
}

} // namespace
