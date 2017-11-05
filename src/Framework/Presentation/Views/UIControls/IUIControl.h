/*
 * IUIControl.h
 *
 *  Created on: Sep 23, 2014
 *      Author: gssdev
 */

#ifndef IUICONTROL_H_
#define IUICONTROL_H_

#include "Framework\Core\Utilities\JsonPacker.h"

namespace generic
{

/**
 * @brief the interface that all the ui controls should follow
 */
class IUIControl : public utility::IConvertableToMap
{
protected:
    std::string id;
};

} // namespace
#endif /* IUICONTROL_H_ */
