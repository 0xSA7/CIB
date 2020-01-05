

#ifndef SETTLEMENTFLOW_H
#define SETTLEMENTFLOW_H

#include "BaseFlow.h"
#include "Framework\AppComponents\FinancialTransactions\Settlement.h"

namespace RefPayApp {

/*
 *
 */
class SettlementFlow : public BaseFlow {
public:
	SettlementFlow();
    virtual ~SettlementFlow();

    virtual FlowReturn execute();

private:
	bool confirmTxn(vfiafc::Transaction &txn);
	int GetOnlineCount(int &nTotalCount);
	int GetAdviceCount(int &nAdviceCount);
};

} /* namespace RefPayApp */
#endif /* SETTLEMENTFLOW_H */
