
/*

 * MPGSSaleCompletionFlow.h
 *
 *  Created on: Feb 10, 2015
 *      Author: Alex Paniutin
 */

#ifndef MPGSSALECOMPLETIONFLOW_H
#define MPGSSALECOMPLETIONFLOW_H

#include "BaseFlow.h"
#include "Framework\AppComponents\FinancialTransactions\MPGSSaleCompletion.h"

namespace RefPayApp {

/*
 *
 */
class MPGSSaleCompletionFlow : public BaseFlow {
public:
	MPGSSaleCompletionFlow();
    virtual ~MPGSSaleCompletionFlow();

    virtual FlowReturn execute();

private:
    void doCommit();//--HSHM--200518--

	bool GetBaseAmount();
	bool PrepareFlowExecution();//--HSHM--071117--
	bool PrepareCardFlowExecution();
	bool GetTrxnData();
	bool checkEGPBIN(int cardEntryMode);
	vfiafc::MPGSSaleCompletion* m_ptr_saleCompletion;//--HSHM--200518--
	bool mTransaction_result;//--HSHM--200518--
	bool mCardResult;//--HSHM--200518--
	bool mVendingResult;//--HSHM--200518--
};

} /* namespace RefPayApp */
#endif /* PURCHASEFLOW_H_ */
