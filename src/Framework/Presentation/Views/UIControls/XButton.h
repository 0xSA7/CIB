/*
 * XButton.h
 *
 *  Created on: Sep 23, 2014
 *      Author: gssdev
 */

#ifndef XBUTTON_H_
#define XBUTTON_H_

#include "BaseUIControl.h"
#include <string>

namespace generic
{

class XButton : public BaseUIControl
{
public:
    XButton(const std::string &caption, int retCode);
    virtual ~XButton();

    virtual utility::StringsMap toMap();

    std::string getCaption();
    bool isFocused();
    int getRetCode();

    void setFocus(bool focused);
private:
    std::string caption;
    bool focused;
    int retCode;
};

}

#endif /* XBUTTON_H_ */
