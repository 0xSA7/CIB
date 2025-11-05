/*
 * PurchaseFlow.h
 *
 *  Created on: Feb 10, 2015
 *      Author: Alex Paniutin
 */

#ifndef PURCHASEFLOW_H_
#define PURCHASEFLOW_H_

#include "BaseFlow.h"
#include "Framework\AppComponents\FinancialTransactions\Purchase.h"
#include "Flows/IPNSaleFlow.h"

namespace RefPayApp {

/*
 *
 */
class PurchaseFlow : public BaseFlow {
public:
    PurchaseFlow(bool bOffline=false, bool bIPN=false);
    virtual ~PurchaseFlow();

    void setTipsAllowedStatus(bool status);
    void setCashbackAllowedStatus(bool status);

	virtual FlowReturn execute();

	void setVendingResult(bool aVendingResult=false){mVendingResult=aVendingResult;};//--HSHM--200518--
	void doCommit();//--HSHM--200518--
	bool ProcessOfflineAmount(); //Eid 250209
private:
	bool processCashbackAmount();
	bool processTipAmount();
	bool processOffline(vfiafc::Purchase &txn);
    bool PrepareFlowExecution();//--HSHM--071117--
    bool PrepareCardFlowExecution();
    bool checkEGPBIN(int cardEntryMode);
    int retryError65(vfiafc::Purchase &txn);
	bool checkCIBCardsDiscount(std::string &pan, std::string &discountAmt, std::string &discountExp);
	bool processCIBCardsDiscount(std::string &discountAmt);
	bool allowedCashback;
	bool allowedTips;
	vfiafc::Purchase* m_ptr_purchase;//--HSHM--200518--
	bool mTransaction_result;//--HSHM--200518--
	bool mCardResult;//--HSHM--200518--
	bool mVendingResult;//--HSHM--200518--
	bool m_bOffline;
	bool m_bIPN;
};
bool isPANExist (const char* PAN,std::string PANranges);
} /* namespace RefPayApp */
#endif /* PURCHASEFLOW_H_ */
