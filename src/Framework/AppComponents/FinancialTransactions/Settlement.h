

#ifndef SETTLEMENT_H_
#define SETTLEMENT_H_

#include "Transaction.h"

namespace vfiafc {

class Settlement : public Transaction {
public:

	Settlement(const TransactionParams& params, std::string bNumber);
	virtual ~Settlement();

	virtual bool execute(int& extendedError);

	void GetTotals();
	bool PrintSettlement();
	int CheckWorkingKey();
private:
	bool PrintSettlement(transaction::GenericDataContainer *transactionDataParam);//--HSHM--
	std::string batchNumber;
};

} /* namespace vfiafc */
#endif /* SETTLEMENT_H_ */
