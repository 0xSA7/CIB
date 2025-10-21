/*
 * IPNTransactionReceipt.h
 *
 *  Created on: Sep 15, 2019
 *      Author: Lenovo
 */

#ifndef SRC_FRAMEWORK_APPCOMPONENTS_IPNTranSACTIONS_IPNTranSACTIONRECEIPT_H_
#define SRC_FRAMEWORK_APPCOMPONENTS_IPNTranSACTIONS_IPNTranSACTIONRECEIPT_H_


#include <string>
#include "Framework\Presentation\Controllers\PrinterViewController.h"
#include "Framework\Core\Card\Card.h"
#include "Framework\Core\Shared\Common.h"
class IPNTransactionReceipt: public PrinterViewController {
public:
	IPNTransactionReceipt(std::string aHTMLFile);
	virtual ~IPNTransactionReceipt();
	void SetCashTotal(std::string strAmt);
	void SetCurrencyTotal(std::string strAmt);
	void SetCustomerCopy(bool bSet) { merchantCopy = !bSet; }
	void SetDuplicate(bool bSet) { _bIsDuplicateCopy = bSet; }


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

	void FormatDateTime(tm *dateTime, std::string &mdate, std::string &mtime);

protected:
	void Reset();


	std::string _HTMLFile;
	std::string _CashTotal;
	std::string _CurrencyTotal;
	bool merchantCopy;
	bool _bIsDuplicateCopy;



    void GetTotalLabelStr(common::TransactionType trType, common::TransactionType trParentType, std::string &str);
};

#endif /* SRC_FRAMEWORK_APPCOMPONENTS_IPNTranSACTIONS_IPNTranSACTIONRECEIPT_H_ */
