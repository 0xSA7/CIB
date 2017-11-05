/*
 * PurchaseFlow.h
 *
 *  Created on: Feb 10, 2015
 *      Author: Alex Paniutin
 */

#ifndef REFUNDFLOW_H
#define REFUNDFLOW_H

#include "BaseFlow.h"
#include "Framework\AppComponents\FinancialTransactions\Refund.h"

namespace RefPayApp {

/*
 *
 */
class RefundFlow : public BaseFlow {
public:
	RefundFlow();
    virtual ~RefundFlow();

    virtual FlowReturn execute();

private:
	bool GetBaseAmount();
	bool processOffline(vfiafc::Refund &txn);

};

} /* namespace RefPayApp */
#endif /* PURCHASEFLOW_H_ */
