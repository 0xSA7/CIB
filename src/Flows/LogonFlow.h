#if 0
/*
 * LogonFlow.h
 *
 *  Created on: Mar 31, 2015
 *      Author: Alex Paniutin
 */

#ifndef LOGONFLOW_H_
#define LOGONFLOW_H_

#include "BaseFlow.h"
#include "Framework\AppComponents\FinancialTransactions\Logon.h"

namespace RefPayApp {

class LogonFlow : public BaseFlow
{
public:
    LogonFlow();
    virtual ~LogonFlow();
    virtual FlowReturn execute();

private:
    vfiafc::TransactionParams params;
};

} /* namespace RefPayApp */
#endif /* LOGONFLOW_H_ */
#endif
