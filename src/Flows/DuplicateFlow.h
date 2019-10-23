/*
 * DuplicateFlow.h
 *
 *  Created on: Sep 22, 2018
 *      Author: Hisham Zaher
 */

#ifndef SRC_FLOWS_DUPLICATEFLOW_H_
#define SRC_FLOWS_DUPLICATEFLOW_H_

#include "BaseFlow.h"
#include "Framework\AppComponents\FinancialTransactions\Duplicate.h"

namespace RefPayApp {

class DuplicateFlow : public BaseFlow {
public:
	DuplicateFlow();
    virtual ~DuplicateFlow();

    virtual FlowReturn execute();

private:
    void doCommit();//--HSHM--200518--

	bool GetTrxnNo();
	//bool processOffline(vfiafc::Duplicate &txn);


	std::string m_transactionNo;
	vfiafc::Duplicate* m_ptr_duplicate;//--HSHM--200518--
	bool mTransaction_result;//--HSHM--200518--
	bool mCardResult;//--HSHM--200518--
	bool mVendingResult;//--HSHM--200518--
};
}//namespace RefPayApp
#endif /* SRC_FLOWS_VOIDFLOW_H_ */
