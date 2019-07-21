

#ifndef UPLOADADVICE_H_
#define UPLOADADVICE_H_

#include "Transaction.h"

namespace vfiafc {

class UploadAdvice : public Transaction {
public:

	UploadAdvice(const TransactionParams& params);
	virtual ~UploadAdvice();

	virtual bool execute(int& extendedError);
	bool GetAdviceCount(int &nTotalCount);

};

} /* namespace vfiafc */
#endif /* UPLOADADVICE_H_ */
