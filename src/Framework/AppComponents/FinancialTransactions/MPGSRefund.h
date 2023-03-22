#if 1
/*


 * MPGSRefund.h
 *
 *  Created on: Feb 18, 2015
 *      Author: gssdev
 */

#ifndef MPGSREFUND_H_
#define MPGSREFUND_H_

#include "Transaction.h"
#include "Framework\Core\Card\Card.h"
#include "Framework\Core\Shared\Amount.h"
#include "Framework\Core\Shared\GenericDataContainer.h"
#include "emv/EMV_CT_Interface.h"

namespace vfiafc {

class MPGSRefund : public Transaction {
public:
	MPGSRefund(const TransactionParams& params);
	MPGSRefund(const TransactionParams& params,transaction::GenericDataContainer * dataContainer);//--HSHM--071117--
	virtual ~MPGSRefund();
	virtual bool execute(int& extendedError);

	int Commit(bool aTransaction_result,bool aCardResult,bool aVendingResult=true);//--HSHM--190418--//--HSHM--200518--

private:

	bool m_bOnlineStarted;

};

} /* namespace vfiafc */
#endif /* MPGSREFUND_H_ */
#endif
