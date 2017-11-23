/*
 * receiptViewController.h
 *
 */

#ifndef receiptVIEWCONTROLLER_H_
#define receiptVIEWCONTROLLER_H_

#include <string>
#include <list>

#include "BViewController.h"

#include "Framework\AppComponents\FinancialTransactions\Transaction.h"

namespace vfiapp {
class receiptViewController : public BViewController  {

public:
	receiptViewController(const vfiafc::TransactionParams& params,transaction::GenericDataContainer * dataContainer);
    virtual ~receiptViewController();

protected:
	/**
	 * Init() will be called from the BViewController::executte() before showing the view.
	 */
	virtual void Init(const vfiafc::TransactionParams& params,transaction::GenericDataContainer * dataContainer);
	virtual int handleUIEvent(int retcode);
	
private:
	const static std::string viewID;
	int counter_;
};
} //namespace vfiapp

#endif /* receiptVIEWCONTROLLER_H_ */
