/*
 * UPGTransactionReceipt.h
 *
 *  Created on: Sep 15, 2019
 *      Author: Lenovo
 */

#ifndef SRC_FRAMEWORK_APPCOMPONENTS_UPGTRANSACTIONS_UPGTRANSACTIONRECEIPT_H_
#define SRC_FRAMEWORK_APPCOMPONENTS_UPGTRANSACTIONS_UPGTRANSACTIONRECEIPT_H_


#include <string>
#include "Framework\Presentation\Controllers\PrinterViewController.h"
#include "Framework\Core\Card\Card.h"
#include "Framework\Core\Shared\Common.h"
class UPGTransactionReceipt: public PrinterViewController {
public:
	UPGTransactionReceipt(std::string aHTMLFile);
	virtual ~UPGTransactionReceipt();
	void SetCashTotal(std::string strAmt);
	void SetCurrencyTotal(std::string strAmt);
	void SetCustomerCopy(bool bSet) { _bIsMerchantCopy = !bSet; }
protected:
	virtual void UpdateFields();

	bool CreateNewReport();


	//from parent
	void BuildMerchantDetails();

	//empty at parent
	void BuildFinacialDetails();
	void BuildTransactionDetails();
	void BuildTransactionTotals();
	void BuildTransactionResult();

	void BuildFooter();



	void SetTransactionReceiptStatusTxt();
    //bool DisplayProgress(); use parent impl.
	bool OnBeforeBuild();
	bool OnAfterBuild();


protected:
	void Reset();


	std::string _HTMLFile;
	std::string _CashTotal;
	std::string _CurrencyTotal;
	bool _bIsMerchantCopy;

    void GetTotalLabelStr(common::TransactionType trType, common::TransactionType trParentType, std::string &str);
};

#endif /* SRC_FRAMEWORK_APPCOMPONENTS_UPGTRANSACTIONS_UPGTRANSACTIONRECEIPT_H_ */
