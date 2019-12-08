
/*

 * SaleCompletionFlow.h
 *
 *  Created on: Feb 10, 2015
 *      Author: Alex Paniutin
 */

#ifndef SALECOMPLETIONFLOW_H
#define SALECOMPLETIONFLOW_H

#include "BaseFlow.h"
#include "Framework\AppComponents\FinancialTransactions\SaleCompletion.h"

namespace RefPayApp {

/*
 *
 */
class SaleCompletionFlow : public BaseFlow {
public:
	SaleCompletionFlow();
    virtual ~SaleCompletionFlow();

    virtual FlowReturn execute();

private:
    void doCommit();//--HSHM--200518--

	bool GetBaseAmount();
	bool processOffline(vfiafc::SaleCompletion &txn);
	bool PrepareFlowExecution();//--HSHM--071117--
	bool PrepareCardFlowExecution();
	bool checkEGPBIN(int cardEntryMode);
	vfiafc::SaleCompletion* m_ptr_saleCompletion;//--HSHM--200518--
	bool mTransaction_result;//--HSHM--200518--
	bool mCardResult;//--HSHM--200518--
	bool mVendingResult;//--HSHM--200518--
	bool m_bOffline;
};

} /* namespace RefPayApp */
#endif /* PURCHASEFLOW_H_ */
