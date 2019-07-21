#if 0
/*
 * LogonFlow.cpp
 *
 *  Created on: Mar 31, 2015
 *      Author: Alex Paniutin
 */

#include "LogonFlow.h"
#include <log/liblog.h>

#include "Framework\Presentation\UI\UIDefines.h"
#include "Framework\Presentation\UI\Translation.h"
#include "Framework\Presentation\Controllers\StatusVC.h"
#include "Framework\Presentation\Controllers\AlertMessageViewController.h"
#include "Framework\AppComponents\Acquirer\SPSAcquirer\SPSAcquirerError.h"
#include "Framework\AppComponents\Acquirer\ProtocolError.h"

namespace RefPayApp
{

LogonFlow::LogonFlow() : BaseFlow()
{
    params.type = common::LOGON;
    params.name = "Logon";
}

LogonFlow::~LogonFlow()
{
}

FlowReturn LogonFlow::execute()
{
    DBGF_TRACE("LogonFlow::execute etnry");

	showProgress();

    vfiafc::Logon logon(params);
    int extendedError = 0;
    bool result = logon.execute(extendedError);
    if (result) {
        generic::AlertMessageViewController::displayNotification(params.name, "Approved");
    }
    else {
        DBGF_ERROR("Purchase failed, error = %d", extendedError);
        if (extendedError == SPS_KI_MISSING_ERROR)
        {
            generic::AlertMessageViewController::displayError(params.name, "Key Injection is missing");
        }
        else if (extendedError == HOST_COMM_CONNECT_ERROR)
        {
            generic::AlertMessageViewController::displayError(params.name, "Cannot establish connection");
        }
        else
        {
            generic::AlertMessageViewController::displayError(params.name, "Failed");
        }
    }

    //TODO: Print result
    // ...

    DBGF_TRACE("LogonFlow::execute done");
    return result? FLOW_RET_OK : FLOW_RET_FAIL;
}


} /* namespace RefPayApp */


#endif
