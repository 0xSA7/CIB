/*
 * VoidFlow.h
 *
 *  Created on: Sep 22, 2018
 *      Author: Hisham Zaher
 */

#ifndef SRC_FLOWS_VOIDFLOW_H_
#define SRC_FLOWS_VOIDFLOW_H_

#include "Flows/BaseFlow.h"
#include "Framework/AppComponents/FinancialTransactions/Void.h"

namespace RefPayApp {

class VoidFlow : public BaseFlow {
public:
	VoidFlow();
    virtual ~VoidFlow();

    virtual FlowReturn execute();

private:
    void doCommit();//--HSHM--200518--

	bool GetTrxnNo();
	bool processOffline(vfiafc::Void &txn);

	bool PrepareFlowExecution();//--HSHM--071117--
	bool PrepareCardFlowExecution();
	std::string m_transactionNo;
	vfiafc::Void* m_ptr_void;//--HSHM--200518--
	bool mTransaction_result;//--HSHM--200518--
	bool mCardResult;//--HSHM--200518--
	bool mVendingResult;//--HSHM--200518--
	bool m_bOffline;
};
}//namespace RefPayApp
#endif /* SRC_FLOWS_VOIDFLOW_H_ */
