/*
 * MPGSPurchaseFLow.h
 *
 *  Created on: May 5, 2021
 *      Author: EMAD
 */

#ifndef SRC_FLOWS_MPGSPURCHASEFLOW_H_
#define SRC_FLOWS_MPGSPURCHASEFLOW_H_

#include "BaseFlow.h"
#include "Framework\AppComponents\FinancialTransactions\MPGSPurchase.h"

namespace RefPayApp {

class MPGSPurchaseFlow: public BaseFlow {
public:
	MPGSPurchaseFlow(bool bOffline = false);
	virtual ~MPGSPurchaseFlow();
	virtual FlowReturn execute();
	void setTipsAllowedStatus(bool status);
	void setCashbackAllowedStatus(bool status);

	void setVendingResult(bool aVendingResult = false) {mVendingResult = aVendingResult;}; //--HSHM--200518--
	void doCommit(); //--HSHM--200518--
private:
	bool processTipAmount();
	bool PrepareFlowExecution(); //--HSHM--071117--
	bool PrepareCardFlowExecution();
	bool checkEGPBIN(int cardEntryMode);
	int retryError65(vfiafc::MPGSPurchase &txn);
	bool allowedCashback;
	bool allowedTips;
	vfiafc::MPGSPurchase* m_ptr_MPGSPurchase; //--HSHM--200518--
	bool mTransaction_result; //--HSHM--200518--
	bool mCardResult; //--HSHM--200518--
	bool mVendingResult; //--HSHM--200518--

};
bool isPANExist(const char* PAN, std::string PANranges);
}

#endif /* SRC_FLOWS_MPGSPURCHASEFLOW_H_ */
