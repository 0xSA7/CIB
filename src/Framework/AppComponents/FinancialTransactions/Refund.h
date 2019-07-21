/*
 * Refund.h
 *
 *  Created on: Feb 18, 2015
 *      Author: gssdev
 */

#ifndef REFUND_H_
#define REFUND_H_

#include "Transaction.h"
#include "Framework\Core\Card\Card.h"
#include "Framework\Core\Shared\Amount.h"
#include "Framework\Core\Shared\GenericDataContainer.h"
#include "emv/EMV_CT_Interface.h"

namespace vfiafc {

class Refund : public Transaction {
public:
	Refund(const TransactionParams& params);
	virtual ~Refund();
	virtual bool execute(int& extendedError);

};

} /* namespace vfiafc */
#endif /* REFUND_H_ */
