/*
 * FlatMenuButton.h
 *
 *  Created on: Jun 17, 2014
 *      Author: gssdev
 */

#ifndef FlatMenuButton_H_
#define FlatMenuButton_H_

#include <string>
#include "XButton.h"

namespace generic
{

class FlatMenuButton : public XButton
{
public:
    FlatMenuButton(const std::string &caption, const std::string &itemCode, int retCode);
    virtual ~FlatMenuButton();

    virtual utility::StringsMap toMap();

    //vfigui::JSObject toJsonObj();

    std::string getItemCode();

private:
    std::string itemCode;
};

}// namespace

#endif /* IMAGEBUTTON_H_ */
