/*
 * BaseUIControl.h
 *
 *  Created on: Sep 23, 2014
 *      Author: gssdev
 */

#ifndef BASEUICONTROL_H_
#define BASEUICONTROL_H_

#include "IUIControl.h"

namespace generic
{

class BaseUIControl : public IUIControl
{
public:
    BaseUIControl();
    virtual ~BaseUIControl();

};

} // namespace
#endif /* BASEUICONTROL_H_ */
