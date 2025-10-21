/*
 * IPNTransaction.h
 *
 *  Created on: May 22, 2024
 *      Author: MKK
 */

#ifndef SRC_FRAMEWORK_APPCOMPONENTS_IPNTransactionS_IPNTransaction_H_
#define SRC_FRAMEWORK_APPCOMPONENTS_IPNTransactionS_IPNTransaction_H_


#include "Framework\AppComponents\FinancialTransactions\IFinancialTransaction.h"
#include "Framework\Core\Card\Card.h"
#include "Framework\Core\Shared\Amount.h"
#include "Framework\Core\Shared\Common.h"
#include "Framework\Core\Shared\GenericDataContainer.h"
namespace vfiafc {

class IPNTransaction: public IFinancialTransaction {
public:
	IPNTransaction(transaction::GenericDataContainer * dataContainer);
	virtual ~IPNTransaction();
	virtual bool execute(int& extendedError) ;
	virtual bool PrintCopy(transaction::GenericDataContainer *transactionDataParam, bool customer);
	void PrintMerchantCopy();
	void PrintCustomerCopy();
	void commit();
	bool PrintIPNDuplicate();
	bool PrintDuplicate(transaction::GenericDataContainer *transactionDataParam);

protected:

	bool ConfirmCustCopy();

    void showProgress(const std::string &header = std::string("Please Wait"), const std::string &message = std::string("Processing Now"));

	bool UpdateTxnInfo();
	transaction::GenericDataContainer *m_pTxnDC;

private:
	void InitDataContainer(transaction::GenericDataContainer * dataContainer);//--HSHM--071117-- added
	void GenerateTransactionID(std::string &txnId);
	bool askPrintCopy(std::string copy);
};

} /* namespace RefPayApp */

#endif /* SRC_FRAMEWORK_APPCOMPONENTS_IPNTransactionS_IPNTransaction_H_ */
