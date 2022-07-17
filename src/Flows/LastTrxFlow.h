/*
 * LastTrxFlow.h
 *
 *  Created on: Feb 28, 2022
 *      Author: Mirna Mohsen
 */

#ifndef SRC_FLOWS_LASTTRXFLOW_H_
#define SRC_FLOWS_LASTTRXFLOW_H_

#include "BaseFlow.h"
#include "Framework\AppComponents\FinancialTransactions\LastTrx.h"

namespace RefPayApp {

class LastTrxFlow : public BaseFlow {
public:
	LastTrxFlow();
    virtual ~LastTrxFlow();

    virtual FlowReturn execute();

private:
    void doCommit();

	bool GetTrxnNo();
	//bool processOffline(vfiafc::Duplicate &txn);


	std::string m_transactionNo;
	vfiafc::LastTrx* m_ptr_lastTrx;
	bool mTransaction_result;//--HSHM--200518--
	bool mCardResult;//--HSHM--200518--
	bool mVendingResult;//--HSHM--200518--
};
}//namespace RefPayApp
#endif /* SRC_FLOWS_LASTTRXFLOW_H_ */
