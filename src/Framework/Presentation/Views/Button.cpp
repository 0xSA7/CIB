/*
 * Button.cpp
 *
 *  Created on: Jun 17, 2014
 *      Author: gssdev
 */

#include "Button.h"

#include "Framework\Core\Utilities\string_utils.h"

namespace generic {

Button::Button() {
    this->Retcode = 0;
}

Button::Button(const std::string &caption, int retcode) {
    this->Caption = caption;
    this->Retcode = retcode;
}


Button::~Button() {
    // TODO Auto-generated destructor stub
}

utility::StringsMap Button::toMap() {
    utility::StringsMap map;
    map["text"] = Caption;
    map["retcode"] = utility::inttostr(Retcode);

    return map;
}

}
