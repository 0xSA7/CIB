#if 1
/*


 * SaleCompletion.h
 *
 *  Created on: Feb 18, 2015
 *      Author: gssdev
 */

#ifndef SALECOMPLETION_H_
#define SALECOMPLETION_H_

#include "Transaction.h"
#include "Framework\Core\Card\Card.h"
#include "Framework\Core\Shared\Amount.h"
#include "Framework\Core\Shared\GenericDataContainer.h"
#include "emv/EMV_CT_Interface.h"

namespace vfiafc {

class SaleCompletion : public Transaction {
public:
	SaleCompletion(const TransactionParams& params);
	SaleCompletion(const TransactionParams& params,transaction::GenericDataContainer * dataContainer);//--HSHM--071117--
	virtual ~SaleCompletion();
	virtual bool execute(int& extendedError);

	int Commit(bool aTransaction_result,bool aCardResult,bool aVendingResult=true);//--HSHM--190418--//--HSHM--200518--

private:

	bool m_bOnlineStarted;

};

} /* namespace vfiafc */
#endif /* SALECOMPLETION_H_ */
#endif
