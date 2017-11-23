/*
 * receiptView.h
 *
 */

#ifndef receiptVIEW_H_
#define receiptVIEW_H_

#include <string>
#include "BaseView.h"
#include "Framework\AppComponents\FinancialTransactions\Transaction.h"
#include "Framework\AppComponents\Acquirer\AcquirerTags.h"
#include "Framework\Core\Card\CardTags.h"
namespace vfiapp {

class receiptView: public BaseView {
public:


public:
	receiptView(
		const std::string &id,
		const vfiafc::TransactionParams& params,
		transaction::GenericDataContainer * dataContainer,
		int timeout = -1
		);
	virtual ~receiptView();
	
protected:
	/**
	 * The Init() function will be called from BaseView's show(), before showing the page.
	 */
	virtual void Init(const vfiafc::TransactionParams& params,transaction::GenericDataContainer * dataContainer);
	
private:
	std::string id_;

	int timeout_;
};

} // namespace vfiapp

#endif /* receiptVIEW_H_ */
