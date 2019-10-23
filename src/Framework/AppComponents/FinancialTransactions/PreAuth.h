#if 1
/*


 * PreAuth.h
 *
 *  Created on: Feb 18, 2015
 *      Author: aelshal
 */

#ifndef PREAUTH_H_
#define PREAUTH_H_

#include "Framework/AppComponents/FinancialTransactions/Transaction.h"
#include "Framework/Core/Card/Card.h"
#include "Framework/Core/Shared/Amount.h"
#include "Framework/Core/Shared/GenericDataContainer.h"
#include "emv/EMV_CT_Interface.h"

namespace vfiafc {

class PreAuth : public Transaction {
public:
	PreAuth(const TransactionParams& params);
	PreAuth(const TransactionParams& params,transaction::GenericDataContainer * dataContainer);//--HSHM--071117--
	virtual ~PreAuth();
	virtual bool execute(int& extendedError);

	int Commit(bool aTransaction_result,bool aCardResult,bool aVendingResult=true);//--HSHM--190418--//--HSHM--200518--

private:

	bool m_bOnlineStarted;

};

} /* namespace vfiafc */
#endif /* PREAUTH_H_ */
#endif
