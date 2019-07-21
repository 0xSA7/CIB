/*
 * Purchase.h
 *
 *  Created on: Feb 18, 2015
 *      Author: gssdev
 */

#ifndef PURCHASE_H_
#define PURCHASE_H_

#include "Transaction.h"
#include "Framework\Core\Card\Card.h"
#include "Framework\Core\Shared\Amount.h"
#include "Framework\Core\Shared\GenericDataContainer.h"
#include "emv/EMV_CT_Interface.h"

namespace vfiafc {

class Purchase : public Transaction {
public:
	Purchase(const TransactionParams& params);
	Purchase(const TransactionParams& params,transaction::GenericDataContainer * dataContainer);//--HSHM--071117--
	virtual ~Purchase();
	virtual bool execute(int& extendedError);
	virtual int CheckWorkingKey();
	virtual int RerverseLastPurchaseTxn();
	int Commit(bool aTransaction_result,bool aCardResult,bool aVendingResult=true);//--HSHM--190418--//--HSHM--200518--

private:
	TransactionParams mPurchaseParams;

	bool m_bOnlineStarted;
};

} /* namespace vfiafc */
#endif /* PURCHASE_H_ */
