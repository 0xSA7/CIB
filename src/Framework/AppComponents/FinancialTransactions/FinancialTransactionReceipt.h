/*
 * FinancialTransactionReceipt.h
 *
 *  Created on: June 11, 2014
 *      Author: Artak Galstyan
 */


#ifndef FINANCIALTRANSACTRECEIPT_H
#define FINANCIALTRANSACTRECEIPT_H

#include <string>
#include "Framework\Presentation\Controllers\PrinterViewController.h"
#include "Framework\Core\Card\Card.h"
#include "Framework\Core\Shared\Common.h"


class FinancialTransactionReceipt : public PrinterViewController
{
public:
    FinancialTransactionReceipt(std::string aHTMLFile);
    virtual ~FinancialTransactionReceipt();

	void SetDisplayTxnResultOption(bool bOption);
	void SetPrintReceiptTypeBanner(bool bOption);
	void SetDisplayProgress(bool bOption);
	void SetCashTotal(std::string strAmt);
	void SetCurrencyTotal(std::string strAmt);
	void InsertSignLine();
	void SetCustomerCopy(bool bSet) { _bIsMerchantCopy = !bSet; }
	void SetDuplicate(bool bSet) { _bIsDuplicateCopy = bSet; }
	bool IsReceiptPrinted();

protected:
	bool CreateNewReport();
	void BuildMerchantDetails();
	void BuildFinacialDetails();
	void BuildTransactionDetails();
	void BuildTransactionTotals();
	void BuildTransactionResult();
	void SetTransactionReceiptStatusTxt();
	void BuildFooter();
    bool DisplayProgress();
	bool OnBeforeBuild();
	bool OnAfterBuild();

protected:
	void Reset();

	void SearchTransactionTags();
	bool GetMaskedCardNum(transaction::GenericDataContainer *pTxnDataCtr, std::string &strOut);
	bool GetMaskedExpiryDate(transaction::GenericDataContainer *pTxnDataCtr, std::string &strOut);
	bool GetCardLabel(transaction::GenericDataContainer *pTxnDataCtr, std::string &strCardLabel);

	std::string _HTMLFile;
	std::string _CashTotal;
	std::string _CurrencyTotal;


	bool _bIsMerchantCopy;
	bool _bInsertSignLine;
	bool _bDisableTxnResultDisplay;
	bool _bDisableReceiptTypeBanner;
	bool _bDisplayProgress;
	bool _bIsDuplicateCopy;
	void GetEntryModeStr(card::ICard::CardEntryMode nMode, std::string &str);
	void GetManualEntryTypeStr(card::ICard::_ManualEntryType nType, std::string &str);
	void GetAccountTypeStr(common::AccountType accType, std::string &str);
	void GetTotalLabelStr(common::TransactionType trType, common::TransactionType trParentType, std::string &str);
};

#endif /* FINANCIALTRANSACTRECEIPT_H */
