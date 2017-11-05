/*
 * XButton.cpp
 *
 *  Created on: Sep 23, 2014
 *      Author: gssdev
 */

#include "XButton.h"
#include "Framework\Core\Utilities\string_utils.h"

namespace generic
{

XButton::XButton(const std::string &caption, int retCode)
{
    this->caption = caption;
    this->retCode = retCode;
    focused = false;
}

XButton::~XButton()
{
    // TODO Auto-generated destructor stub
}

utility::StringsMap XButton::toMap()
{
    utility::StringsMap map;
    map["text"] = caption;
    map["retcode"] = utility::inttostr(retCode);

    if (focused)
    {
        map["focused"] = "true";
        map["access_key"] = "13";
        map["first_fltr_bttn"] = "first_fltr_bttn";
    }

    return map;
}

std::string XButton::getCaption()
{
    return caption;
}

bool XButton::isFocused()
{
    return focused;
}

int XButton::getRetCode()
{
    return retCode;
}

void XButton::setFocus(bool focused)
{
    this->focused = focused;
}


}
