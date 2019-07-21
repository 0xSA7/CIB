
#ifndef CASHOUT_H_
#define CASHOUT_H_

#include "Transaction.h"

namespace vfiafc {

class Cashout : public Transaction {
public:
	Cashout(const TransactionParams& params);
	virtual ~Cashout();
	virtual bool execute(int& extendedError);

};

} /* namespace vfiafc */
#endif /* REFUND_H_ */
