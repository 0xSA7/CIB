
#include "IPNTransactionReceipt.h"

#include "Framework\AppComponents\Acquirer\IAcquirer.h"
#include <stdio.h>
#include <stdlib.h>
#include <iostream>
#include <string>
#include <sstream>
#include <iomanip>
#include <log/liblog.h>
#include "Framework\Presentation\UI\Translation.h"
#include "Framework\Core\Shared\TransactionTags.h"
#include "Framework\Core\Shared\TransactionInfo.h"
#include "Framework\Core\Card\CardTags.h"

#include "Framework/AppComponents/Card/MerchantTags.h"
#include "Framework\AppComponents\Acquirer\AcquirerTags.h"

#include "Framework\AppComponents\Acquirer\UPG_Tags.h"
#include "Framework\Core\Utilities\string_utils.h"
#include "Framework\Core\Shared\Amount.h"
#include "Framework\Presentation\Controllers\StatusVC.h"
#include "Framework\AppComponents\Acquirer\IPN_tags.h"


IPNTransactionReceipt::IPNTransactionReceipt(std::string aHTMLFile){
	_HTMLFile=aHTMLFile;
	Reset();
}

IPNTransactionReceipt::~IPNTransactionReceipt() {
	// TODO Auto-generated destructor stub
}
void IPNTransactionReceipt::Reset()
{
	_CashTotal = "";
	_CurrencyTotal = "";
	_bIsDuplicateCopy = false;

}
void IPNTransactionReceipt::SetCashTotal(std::string strAmt)
{
	_CashTotal = strAmt;
}

void IPNTransactionReceipt::SetCurrencyTotal(std::string strAmt)
{
	_CurrencyTotal = strAmt;
}

void IPNTransactionReceipt::GetTotalLabelStr(common::TransactionType trType, common::TransactionType trParentType, std::string &str)
{
	str = tr2(UI_STR_TOTAL_AMT);

}
//////////////////////////////////////////////////////////////////////////
//overrides
void IPNTransactionReceipt::UpdateFields(){
	if(m_pTxnDataCtr){

		m_pTxnDataCtr->GetDataString(TAG_MER_NAME,_merchantPrintInfo._strName);

		m_pTxnDataCtr->GetDataString(TAG_IPN_terminal_id, _merchantPrintInfo._str_QR_TID);
		m_pTxnDataCtr->GetDataString(TAG_IPN_merchant_id, _merchantPrintInfo._str_QR_MID);

		m_pTxnDataCtr->GetDataString(TAG_ACQ_M_TID, _merchantPrintInfo._strTID);
		m_pTxnDataCtr->GetDataString(TAG_ACQ_M_MID, _merchantPrintInfo._strMID);

		//set date and time
		tm dateTime = {0};
		m_pTxnDataCtr->GetDateTime(TAG_TXN_DATE_TIME, dateTime);
		FormatDateTime(&dateTime,m_strDate,m_strTime);

	}
}

void IPNTransactionReceipt::FormatDateTime(tm *dateTime, std::string &mdate, std::string &mtime)
{
	if (dateTime == 0)
	{
		DBGF_ERROR("Cannot build the date %d", dateTime);
		return;
	}

	char szTimeBuff[64];
	strftime(szTimeBuff, 64, "%H:%M:%S", dateTime);
	mtime = szTimeBuff;

	strftime(szTimeBuff, 64, "%d/%m/%y", dateTime);
	mdate = szTimeBuff;
}

bool IPNTransactionReceipt::CreateNewReport()
{
	_view = new PrinterView(_HTMLFile);

	if(_view == NULL)
	{
		LOGF_ERROR("Failed to create a Printer view object (out of memory?)");
		return false;
	}

	return true;
}

bool IPNTransactionReceipt::OnBeforeBuild()
{

	return true;
}

bool IPNTransactionReceipt::OnAfterBuild()
{
	_view->setAsyncMode(true);

	return true;
}

void IPNTransactionReceipt::BuildMerchantDetails(){
	_view->SetMerchantInfo(&_merchantPrintInfo);

	std::string data = "";
	m_pTxnDataCtr->GetDataString(TAG_IPN_data_customer_ref_num,data);
	if (data != "")
		_view->SetCustRef(data);

	data = "";
	m_pTxnDataCtr->GetDataString(TAG_IPN_data_merchant_ref_number,data);
	if (data != "")
		_view->SetMerRef(data);

}
void IPNTransactionReceipt::BuildFinacialDetails(){

	int lTrxID;
	m_pTxnDataCtr->GetDataInt(TAG_TXN_TRN_TYPE,lTrxID);


	transaction::TagStatus tagStat = transaction::TAG_NOTFOUND;
	long txnInfo = 0;
	m_pTxnDataCtr->GetDataLong(TAG_TXN_INFO, txnInfo);
	int txnStatus = common::UNKNOWN;
	m_pTxnDataCtr->GetDataInt(TAG_TXN_TRN_STATUS,txnStatus);
	std::string strData;

	///////////////////////////////////////////////////////////////////////////
	strData.clear();
	common::Amount baseAmt;
	m_pTxnDataCtr->GetDataAmount(TAG_TXN_BASE_AMT, baseAmt);
	_view->SetTotal1("Amount", baseAmt.GetFormattedValue(common::Amount::PREFIX_CURR_SYMBOL));

	bool tipped = false;
	m_pTxnDataCtr->GetDataBool(TAG_IPN_data_tip, tipped);
	if (tipped){
		strData.clear();
		m_pTxnDataCtr->GetDataString(TAG_IPN_data_paid_tip, strData);
		_view->SetTotal3("Tips", strData);
	}

	/////////////////////////////////////////////////////////////////////////
	strData.clear();
	m_pTxnDataCtr->GetDataString(TAG_IPN_data_payer_address, strData);
	if(strData.length())
	{
		_view->SetPayerName(strData);
	}

	//////////////////////////////////////////////////////////////////////////
	//////////////////////////////////////////////////////////////////////////
	strData.clear();
	m_pTxnDataCtr->GetDataString(TAG_IPN_data_payer_address, strData);
	if(strData.length()>8){
		//need to mask
		std::string lMaskedPayerNum;
		lMaskedPayerNum=strData.substr(0,3);
		//--Mirna--260622--according to V9.14.03.22 req
		//--Mirna--260922--according to V9.31.08.22 req
		lMaskedPayerNum+="*****";
		lMaskedPayerNum+=strData.substr(4+4);
		_view->SetPayerNum(lMaskedPayerNum);
	}
	else
	{
		//--260622--Mirna--according to v9.14.03.22 , payer num should be displayed even if it was null
		_view->SetPayerNum("");
	}
	//////////////////////////////////////////////////////////////////////////
	strData.clear();

	//--260622----according to V9.14.03.22 req remove "UPG"
	//_view->SetEnrtryMode("UPG");

	///////////////////////////////////////////////////////////////////////////

}

void IPNTransactionReceipt::BuildTransactionDetails(){

	_view->SetMerchantCustCopyIndicator(merchantCopy);
	PrinterViewController::BuildTransactionDetails();
}

void IPNTransactionReceipt::BuildTransactionTotals(){

	transaction::TagStatus tagStat = transaction::TAG_NOTFOUND;

	std::stringstream ss;

	common::Amount totalAmt;
	tagStat = m_pTxnDataCtr->GetDataAmount(TAG_TXN_BASE_AMT, totalAmt);

	if(tagStat == transaction::TAG_FOUND){

		_view->SetTotal1(tr2(UI_STR_TOTAL_AMT), totalAmt.GetFormattedValue(common::Amount::PREFIX_CURR_SYMBOL));
	}

}
void IPNTransactionReceipt::SetTransactionReceiptStatusTxt()
{
	long txnInfo = 0L;
	int lTrxStatus=common::DECLINED;
	int lHostDec=HOST_DECLINED;
	m_pTxnDataCtr->GetDataInt(TAG_TXN_HOST_DECISION, lHostDec);
	m_pTxnDataCtr->GetDataInt(TAG_TXN_TRN_STATUS,lTrxStatus);
	m_pTxnDataCtr->GetDataLong(TAG_TXN_INFO, txnInfo);

	std::string ReceiptStatusTXT;
	if(common::APPROVED==lTrxStatus)
	{
		std::string responseCode;
		m_pTxnDataCtr->GetDataString(TAG_IPN_data_txn_response_code, responseCode);
		int txnType;
		m_pTxnDataCtr->GetDataInt(TAG_TXN_TRN_TYPE, txnType);
		if (responseCode == "20308" && (txnType == common::IPN_REFUND ||txnType == common::IPN_REFUND_INQ)){
			ReceiptStatusTXT = "Refund in Progress";
			ReceiptStatusTXT+="\r\n";
			ReceiptStatusTXT+="جاري رد المعاملة";
		}else{
			ReceiptStatusTXT=tr(UI_STR_TRAN_APPROVED)+ " "+tr(UI_STR_TRANSACTION);
			Translation::setLocale(1);
			ReceiptStatusTXT+="\r\n";
			ReceiptStatusTXT+="عملية مقبولة";
			Translation::setLocale(0);
		}
	}
	else if (common::CANCELLED==lTrxStatus)
	{
		bool cancelled_by_merchant;
		m_pTxnDataCtr->GetDataBool(TAG_IPN_cancelled_by_merchant, cancelled_by_merchant);

		ReceiptStatusTXT=tr(UI_STR_TRAN_CANCELLED)+ " "+tr(UI_STR_TRANSACTION);
		if (cancelled_by_merchant)
			ReceiptStatusTXT+="By Merchant";
		Translation::setLocale(1);
		ReceiptStatusTXT+="\r\n";
		ReceiptStatusTXT+="عملية ملغاة";
		if (cancelled_by_merchant)
			ReceiptStatusTXT+=" من قبل التاجر";
		Translation::setLocale(0);
	}
	else
	{
		ReceiptStatusTXT=tr(UI_STR_TRAN_DECLINED)+ " "+tr(UI_STR_TRANSACTION);
		Translation::setLocale(1);
		ReceiptStatusTXT+="\r\n";
		ReceiptStatusTXT+="عملية مرفوضة";
		Translation::setLocale(0);

		std::string message = "";
		m_pTxnDataCtr->GetDataString(TAG_IPN_message, message);
		if (message !=""){
			ReceiptStatusTXT+="\r\n----------------\r\n";
			ReceiptStatusTXT+= message;
		}
	}
	_view->SetDuplicate(_bIsDuplicateCopy);
	m_pTxnDataCtr->SetDataString(TAG_TXN_RECEIPT_STATUS_TEXT, ReceiptStatusTXT);
}
void IPNTransactionReceipt::BuildTransactionResult(){
	SetTransactionReceiptStatusTxt();
	std::string statusText = "";
	std::string statusAdditionalText = "";

	m_pTxnDataCtr->GetDataString(TAG_TXN_RECEIPT_STATUS_TEXT, statusText);
	m_pTxnDataCtr->GetDataString(TAG_TXN_RECEIPT_ADDITIONAL_STATUS_TEXT, statusAdditionalText);

	if(!statusText.empty())
		_view->SetTransactionRes1(statusText);


	if(!statusAdditionalText.empty())
		_view->SetTransactionRes2(statusAdditionalText);
}

void IPNTransactionReceipt::BuildFooter(){
	if(!_showFooter)
		return;

	PrinterViewController::BuildFooter();

	std::string footer;

	transaction::TagStatus tagStat = m_pTxnDataCtr->GetDataString(TAG_TXN_RECEIPT_FOOTER, footer);
	if(tagStat != transaction::TAG_FOUND)
	{
		return;
	}

	utility::replaceStringInPlace(footer, "/", "\n");
	_view->SetFooter(footer);

	_view->SetDuplicate(_bIsDuplicateCopy);
};

