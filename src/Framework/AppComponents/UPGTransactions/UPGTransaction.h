/*
 * UPGTransaction.h
 *
 *  Created on: Sep 8, 2019
 *      Author: Lenovo
 */

#ifndef SRC_FRAMEWORK_APPCOMPONENTS_UPGTRANSACTIONS_UPGTRANSACTION_H_
#define SRC_FRAMEWORK_APPCOMPONENTS_UPGTRANSACTIONS_UPGTRANSACTION_H_


#include "Framework\AppComponents\FinancialTransactions\IFinancialTransaction.h"
#include "Framework\Core\Card\Card.h"
#include "Framework\Core\Shared\Amount.h"
#include "Framework\Core\Shared\Common.h"
#include "Framework\Core\Shared\GenericDataContainer.h"
namespace vfiafc {

class UPGTransaction: public IFinancialTransaction {
public:
	UPGTransaction(transaction::GenericDataContainer * dataContainer);
	virtual ~UPGTransaction();
	virtual bool execute(int& extendedError) { return false; }
protected:

	virtual bool PrintMerchantCopy(transaction::GenericDataContainer *transactionDataParam);
	virtual bool PrintCustomerCopy(transaction::GenericDataContainer *transactionDataParam);
    void showProgress(const std::string &header = std::string("Please Wait"), const std::string &message = std::string("Processing Now"));

	bool UpdateTxnInfo();
	transaction::GenericDataContainer *m_pTxnDC;

private:
	void InitDataContainer(transaction::GenericDataContainer * dataContainer);//--HSHM--071117-- added
	void GenerateTransactionID(std::string &txnId);
	bool askPrintCopy(std::string copy);
	bool PrintISOLogs();
};

} /* namespace RefPayApp */

#endif /* SRC_FRAMEWORK_APPCOMPONENTS_UPGTRANSACTIONS_UPGTRANSACTION_H_ */
