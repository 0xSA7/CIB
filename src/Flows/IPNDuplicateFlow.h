/*
 * IPNDuplicateFlow.h
 *
 *  Created on: April 22, 2025
 *      Author: Abdelazim
 */

#ifndef SRC_FLOWS_IPNDuplicateFlow_H_
#define SRC_FLOWS_IPNDuplicateFlow_H_

#include "BaseFlow.h"
#include "Framework/AppComponents/IPNTransactions/IPNDuplicate.h"


namespace RefPayApp {

class IPNDuplicateFlow : public BaseFlow {
public:
	IPNDuplicateFlow();
    virtual ~IPNDuplicateFlow();

    virtual FlowReturn execute();

private:
    void doCommit();//--HSHM--200518--

	bool GetTrxnRRN();
	//bool processOffline(vfiafc::Duplicate &txn);


	std::string m_transactionNo;
	vfiafc::IPNDuplicate* m_ptr_duplicate;//--HSHM--200518--
	bool mTransaction_result;//--HSHM--200518--
	bool mCardResult;//--HSHM--200518--
	bool mVendingResult;//--HSHM--200518--
};
}//namespace RefPayApp
#endif /* SRC_FLOWS_VOIDFLOW_H_ */
