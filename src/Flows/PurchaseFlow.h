/*
 * PurchaseFlow.h
 *
 *  Created on: Feb 10, 2015
 *      Author: Alex Paniutin
 */

#ifndef PURCHASEFLOW_H_
#define PURCHASEFLOW_H_

#include "BaseFlow.h"
#include "Framework\AppComponents\FinancialTransactions\Purchase.h"

namespace RefPayApp {

/*
 *
 */
class PurchaseFlow : public BaseFlow {
public:
    PurchaseFlow();
    virtual ~PurchaseFlow();

    void setTipsAllowedStatus(bool status);
    void setCashbackAllowedStatus(bool status);

	virtual FlowReturn execute();
 
private:
	bool processCashbackAmount();
	bool processTipAmount();
	bool processOffline(vfiafc::Purchase &txn);
    bool PrepareFlowExecution();//--HSHM--071117--
	bool allowedCashback;
	bool allowedTips;

};

} /* namespace RefPayApp */
#endif /* PURCHASEFLOW_H_ */
