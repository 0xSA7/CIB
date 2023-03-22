/*
 * MPGSPurchase.h
 *
 *  Created on: May 5, 2021
 *      Author: EMAD
 */

#ifndef MPGSPURCHASE_H_
#define MPGSPURCHASE_H_

#include "Transaction.h"
#include "Framework\Core\Card\Card.h"
#include "Framework\Core\Shared\Amount.h"
#include "Framework\Core\Shared\GenericDataContainer.h"
#include "emv/EMV_CT_Interface.h"

namespace vfiafc {

class MPGSPurchase : public Transaction {
public:
	MPGSPurchase(const TransactionParams& params);
	MPGSPurchase(const TransactionParams& params,transaction::GenericDataContainer * dataContainer);//--HSHM--071117--
	virtual ~MPGSPurchase();
	virtual bool execute(int& extendedError);
	virtual int RerverseLastPurchaseTxn();
	int Commit(bool aTransaction_result,bool aCardResult,bool aVendingResult=true);//--HSHM--190418--//--HSHM--200518--

private:
	TransactionParams mPurchaseParams;

	bool m_bOnlineStarted;
};

} /* namespace vfiafc */
#endif /* MPGSPURCHASE_H_ */
