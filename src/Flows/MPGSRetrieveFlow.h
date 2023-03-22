/*
 * MPGSRetrieveFlow.h
 *
 *  Created on: Nov 08, 2022
 *      Author: Emad Hamdy
 */

#ifndef SRC_FLOWS_MPGSRETRIEVEFLOW_H_
#define SRC_FLOWS_MPGSRETRIEVEFLOW_H_

#include "BaseFlow.h"
#include "Framework\AppComponents\FinancialTransactions\MPGSRetrieve.h"
#include "Framework\AppComponents\FinancialTransactions\Transaction.h"


namespace RefPayApp {

class MPGSRetrieveFlow: public BaseFlow {
public:
	MPGSRetrieveFlow(bool bOffline = false);
	virtual ~MPGSRetrieveFlow();
	virtual FlowReturn execute();
	void setTipsAllowedStatus(bool status);
	void setCashbackAllowedStatus(bool status);

	void setVendingResult(bool aVendingResult = false) {mVendingResult = aVendingResult;}; //--HSHM--200518--
	void doCommit(); //--HSHM--200518--
	bool ProcessOfflineAmount(); //Eid 250209
private:
	bool GetTrxnData();
	bool processTipAmount();
	bool PrepareFlowExecution();//--HSHM--071117--
	bool allowedCashback;
	bool allowedTips;
	vfiafc::MPGSRetrieve* m_ptr_MPGSRetrieve; //--HSHM--200518--
	bool mTransaction_result; //--HSHM--200518--
	bool mCardResult; //--HSHM--200518--
	bool mVendingResult; //--HSHM--200518--
	bool m_bOffline;

};
bool isPANExist(const char* PAN, std::string PANranges);
}

#endif /* SRC_FLOWS_MPGSRetrieveFlow_H_ */
