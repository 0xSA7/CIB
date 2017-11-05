/*
 * FlatMenuVC.cpp
 *
 *  Created on: Apr 14, 2014
 *      Author: Alex Paniutin
 */

#include "FlatMenuVC.h"
#include <log/liblog.h>
#include "Framework\Presentation\UI\UIDefines.h"
#include "Framework\Presentation\UI\Translation.h"

#include "Framework\Presentation\Views\UIControls\FlatMenuButton.h"
#include "Framework\Core\Shared\Common.h"

using namespace flatMenuVCNS;

namespace generic
{

FlatMenuVC::FlatMenuVC()
{
    init();
}

FlatMenuVC::~FlatMenuVC()
{
    clearButtons();
}

void FlatMenuVC::init()
{
    setTitle(tr(UI_STR_TRANSACTION_TYPE));
    nextFreeRetCode = baseButtonRetCode;

    // read the config to enable/disable some buttons

    /*
    bool userManagerEnabled = false;
    ApplicationContext::getConfigManager()->get(config::CONFIG_TERMINAL_FLAT_MENU_USER_MANAGER_ENABLE,
            userManagerEnabled);
    */
    type = common::UNDEFINED;
}

void FlatMenuVC::setTransactionType(common::TransactionType type)
{
    this->type = type;
}

common::TransactionType FlatMenuVC::getTransactionType()
{
    return type;
}

void FlatMenuVC::addFlatMenuItem(const std::string &name, const std::string &code, common::TransactionType type)
{
    int retcode = nextFreeRetCode;
    // the button object will be removed in clearButtons()
    FlatMenuButton *button = new FlatMenuButton(name, code, retcode);
    mapButtons[retcode] = type;
    addButton(button);

    ++nextFreeRetCode;
}

int FlatMenuVC::handleUIEvent(int returnCode)
{
    int retvalue = FilteredButtonsVC::handleUIEvent(returnCode);

    if ((getReturnType() == VC_EVT_RET_VALUE) && getSelectedUIButton())
    {
        int buttonRetCode = getSelectedUIButton()->getRetCode();

        std::map<int, common::TransactionType>::iterator it = mapButtons.find(buttonRetCode);
        if (it != mapButtons.end())
        {
            type = it->second;
            setReturnType(VC_EVT_RET_VALUE);
            retvalue = TerminateExecution;
        }
        else
        {
            scheduleRefreshView();
            retvalue = ContinueExecution;
        }
    }

    return retvalue;
}

} // namespace generic
