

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
	SettlementFlow(int showMessage =1);
    virtual ~SettlementFlow();

    virtual FlowReturn execute();
    FlowReturn autoExecute();

    int GetApprovedCount(int &nApprovedCount);
private:
	bool confirmTxn(vfiafc::Transaction &txn);
	int GetOnlineCount(int &nTotalCount);
	int GetAdviceCount(int &nAdviceCount);

	int showMessage;
};

} /* namespace RefPayApp */
#endif /* SETTLEMENTFLOW_H */
