/*
 * PurchaseFlow.h
 *
 *  Created on: May 10, 2023
 *      Author: Ahmed Elshal
 */

#ifndef PURCHASECARREFOURFLOW_H_
#define PURCHASECARREFOURFLOW_H_

#include "BaseFlow.h"
#include "Framework\AppComponents\FinancialTransactions\Purchase.h"

namespace RefPayApp {

/*
 *
 */
class PurchaseCarrefourFlow : public BaseFlow {
public:
	PurchaseCarrefourFlow(bool bOffline=false);
    virtual ~PurchaseCarrefourFlow();

    void setTipsAllowedStatus(bool status);
    void setCashbackAllowedStatus(bool status);

	virtual FlowReturn execute();

	void setVendingResult(bool aVendingResult=false){mVendingResult=aVendingResult;};//--HSHM--200518--
	void doCommit();//--HSHM--200518--
	bool ProcessOfflineAmount(); //Eid 250209
private:

	//Carrefour
	void setStartEMVTrxTags();
	void setUpdateEMVTrxTags();
	////////////////////////////////////




	bool processCashbackAmount();
	bool processTipAmount();
	bool processOffline(vfiafc::Purchase &txn);
    bool PrepareFlowExecution();//--HSHM--071117--
    bool PrepareCardFlowExecution();

    int retryError65(vfiafc::Purchase &txn);
	bool allowedCashback;
	bool allowedTips;
	vfiafc::Purchase* m_ptr_purchase;//--HSHM--200518--
	bool mTransaction_result;//--HSHM--200518--
	bool mCardResult;//--HSHM--200518--
	bool mVendingResult;//--HSHM--200518--
	bool m_bOffline;
};
bool isPANExist (const char* PAN,std::string PANranges);
} /* namespace RefPayApp */
#endif /* PURCHASECARREFOURFLOW_H_ */
