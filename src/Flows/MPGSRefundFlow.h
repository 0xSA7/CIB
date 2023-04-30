
/*

 * MPGSRefundFlow.h
 *
 *  Created on: Feb 10, 2015
 *      Author: Alex Paniutin
 */

#ifndef MPGSREFUNDFLOW_H
#define MPGSREFUNDFLOW_H

#include "BaseFlow.h"
#include "Framework\AppComponents\FinancialTransactions\MPGSRefund.h"

namespace RefPayApp {

/*
 *
 */
class MPGSRefundFlow : public BaseFlow {
public:
	MPGSRefundFlow();
    virtual ~MPGSRefundFlow();

    virtual FlowReturn execute();

private:
    void doCommit();//--HSHM--200518--

	bool GetBaseAmount();
	bool PrepareFlowExecution();//--HSHM--071117--
	bool PrepareCardFlowExecution();
	bool checkEGPBIN(int cardEntryMode);
	bool GetTrxnData();//--EMAD--180423--
	vfiafc::MPGSRefund* m_ptr_MPGSrefund;//--HSHM--200518--
	bool mTransaction_result;//--HSHM--200518--
	bool mCardResult;//--HSHM--200518--
	bool mVendingResult;//--HSHM--200518--
};

} /* namespace RefPayApp */
#endif /* PURCHASEFLOW_H_ */
