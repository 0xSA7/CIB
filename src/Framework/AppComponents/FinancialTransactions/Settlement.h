

#ifndef SETTLEMENT_H_
#define SETTLEMENT_H_

#include "Transaction.h"

namespace vfiafc {

class Settlement : public Transaction {
public:

	Settlement(const TransactionParams& params);
	virtual ~Settlement();

	virtual bool execute(int& extendedError);

	void GetTotals();
};

} /* namespace vfiafc */
#endif /* SETTLEMENT_H_ */
