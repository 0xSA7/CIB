/*
 * KeyValueButton.cpp
 *
 *  Created on: Jun 17, 2014
 *      Author: gssdev
 */

#include "KeyValueButton.h"
#include "Framework\Core\Utilities\string_utils.h"

namespace generic
{
#define LABEL_VAR_NAME "label_text"
#define DATA_VAR_NAME "data_text"
#define RETCODE_VAR_NAME "retcode"
#define DISABLED_VAR_NAME "disabled"

KeyValueButton::KeyValueButton()
{
    itemEnabled = true;
    num_key = 0;
}

KeyValueButton::KeyValueButton(std::string key, std::string value, int retcode)
: Button(key, retcode)
{
    this->value = value;
    itemEnabled = true;
    num_key = 0;
}

utility::StringsMap KeyValueButton::toMap()
{
    utility::StringsMap map;
    map[LABEL_VAR_NAME] = Caption;
    map[DATA_VAR_NAME] = value;
    map[RETCODE_VAR_NAME] = utility::inttostr(Retcode);
    if (!itemEnabled)
    {
        map[DISABLED_VAR_NAME] = DISABLED_VAR_NAME;
    }

    return map;
}

KeyValueButton::~KeyValueButton()
{
    // TODO Auto-generated destructor stub
}

}
