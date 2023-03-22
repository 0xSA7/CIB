#if 1
/*


 * MPGSPreAuth.h
 *
 *  Created on: Feb 18, 2015
 *      Author: aelshal
 */

#ifndef MPGSPREAUTH_H_
#define MPGSPREAUTH_H_

#include "Framework/AppComponents/FinancialTransactions/Transaction.h"
#include "Framework/Core/Card/Card.h"
#include "Framework/Core/Shared/Amount.h"
#include "Framework/Core/Shared/GenericDataContainer.h"
#include "emv/EMV_CT_Interface.h"

namespace vfiafc {

class MPGSPreAuth : public Transaction {
public:
	MPGSPreAuth(const TransactionParams& params);
	MPGSPreAuth(const TransactionParams& params,transaction::GenericDataContainer * dataContainer);//--HSHM--071117--
	virtual ~MPGSPreAuth();
	virtual bool execute(int& extendedError);

	int Commit(bool aTransaction_result,bool aCardResult,bool aVendingResult=true);//--HSHM--190418--//--HSHM--200518--

private:

	bool m_bOnlineStarted;

};

} /* namespace vfiafc */
#endif /* MPGSPreAuth_H_ */
#endif
