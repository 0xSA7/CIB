#if 1
/*


 * Installment.h
 *
 *  Created on: Feb 18, 2015
 *      Author: gssdev
 */

#ifndef INSTALMMENT_H_
#define INSTALLMENT_H_

#include "Transaction.h"
#include "Framework\Core\Card\Card.h"
#include "Framework\Core\Shared\Amount.h"
#include "Framework\Core\Shared\GenericDataContainer.h"
#include "emv/EMV_CT_Interface.h"

namespace vfiafc {

class Installment : public Transaction {
public:
	Installment(const TransactionParams& params);
	Installment(const TransactionParams& params,transaction::GenericDataContainer * dataContainer);//--HSHM--071117--
	virtual ~Installment();
	virtual bool execute(int& extendedError);

	int Commit(bool aTransaction_result,bool aCardResult,bool aVendingResult=true);//--HSHM--190418--//--HSHM--200518--
	int CheckWorkingKey();
private:

	bool m_bOnlineStarted;

};

} /* namespace vfiafc */
#endif /* Installment */
#endif
