/*
 * MPGSVoidFLow.h
 *
 *  Created on: May 5, 2021
 *      Author: EMAD
 */

#ifndef SRC_FLOWS_MPGSVOIDFLOW_H_
#define SRC_FLOWS_MPGSVOIDFLOW_H_

#include "BaseFlow.h"
#include "Framework\AppComponents\FinancialTransactions\MPGSVoid.h"

namespace RefPayApp {

class MPGSVoidFlow: public BaseFlow {
public:
	MPGSVoidFlow(bool bOffline = false);
	virtual ~MPGSVoidFlow();
	virtual FlowReturn execute();
	void setTipsAllowedStatus(bool status);
	void setCashbackAllowedStatus(bool status);

	void setVendingResult(bool aVendingResult = false) {mVendingResult = aVendingResult;}; //--HSHM--200518--
	void doCommit(); //--HSHM--200518--
private:
	bool GetTrxnData();
	bool processTipAmount();
	bool PrepareFlowExecution();//--HSHM--071117--
	bool PrepareCardFlowExecution();
	bool processOffline(vfiafc::MPGSVoid &txn);
	bool allowedCashback;
	bool allowedTips;
	vfiafc::MPGSVoid* m_ptr_MPGSVoid; //--HSHM--200518--
	bool mTransaction_result; //--HSHM--200518--
	bool mCardResult; //--HSHM--200518--
	bool mVendingResult; //--HSHM--200518--

};
bool isPANExist(const char* PAN, std::string PANranges);
}

#endif /* SRC_FLOWS_MPGSVOIDFLOW_H_ */
