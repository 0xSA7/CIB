/*
 * MPGSRetrieve.h
 *
 *  Created on: Nov 08, 2021
 *      Author: Emad Hamdy
 */

#ifndef MPGSRETRIEVE_H_
#define MPGSRETRIEVE_H_

#include "Transaction.h"
#include "Framework\Core\Card\Card.h"
#include "Framework\Core\Shared\Amount.h"
#include "Framework\Core\Shared\GenericDataContainer.h"
#include "emv/EMV_CT_Interface.h"

namespace vfiafc {

class MPGSRetrieve : public Transaction {
public:
	MPGSRetrieve(const TransactionParams& params);
	MPGSRetrieve(const TransactionParams& params,transaction::GenericDataContainer * dataContainer);//--HSHM--071117--
	virtual ~MPGSRetrieve();
	virtual bool execute(int& extendedError);
	virtual int RerverseLastPurchaseTxn();
	int Commit(bool aTransaction_result,bool aCardResult,bool aVendingResult=true);//--HSHM--190418--//--HSHM--200518--

};

} /* namespace vfiafc */
#endif /* MPGSRetrieve_H_ */
