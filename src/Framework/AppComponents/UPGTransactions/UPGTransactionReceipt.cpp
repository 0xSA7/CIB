/*
 * UPGTransactionReceipt.cpp
 *
 *  Created on: Sep 15, 2019
 *      Author: Lenovo
 */

#include "UPGTransactionReceipt.h"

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
#include "Framework\AppComponents\Acquirer\AcquirerTags.h"

#include "Framework\AppComponents\Acquirer\UPG_Tags.h"
#include "Framework\Core\Utilities\string_utils.h"
#include "Framework\Core\Shared\Amount.h"
#include "Framework\Presentation\Controllers\StatusVC.h"
#include "Framework\AppComponents\AppComponents.h"
#include "Framework\AppComponents\Card\MerchantTags.h"
#include "Framework/AppComponents/Config/keys_config.h"

UPGTransactionReceipt::UPGTransactionReceipt(std::string aHTMLFile)
{
	_HTMLFile=aHTMLFile;
	Reset();
}

UPGTransactionReceipt::~UPGTransactionReceipt() {
	// TODO Auto-generated destructor stub
}
void UPGTransactionReceipt::Reset()
{
	_CashTotal = "";
	_CurrencyTotal = "";
}
void UPGTransactionReceipt::SetCashTotal(std::string strAmt)
{
	_CashTotal = strAmt;
}

void UPGTransactionReceipt::SetCurrencyTotal(std::string strAmt)
{
	_CurrencyTotal = strAmt;
}

void UPGTransactionReceipt::GetTotalLabelStr(common::TransactionType trType, common::TransactionType trParentType, std::string &str)
{
            str = tr2(UI_STR_TOTAL_AMT);

}
//////////////////////////////////////////////////////////////////////////
//overrides
void UPGTransactionReceipt::UpdateFields()
{
	if(m_pTxnDataCtr)
	{
		transaction::TagStatus tagStat = transaction::TAG_NOTFOUND;
		//Merchant name and address
		std::string MerchName="";
		std::string MerchAddress="";
		std::string MerchCity ="";
		std::string MerchCountry ="";
		AppComponents::getInstance()->getConfig()->get(config::CONFIG_MERCHANT_MERCHANT_NAME, MerchName);
		_merchantPrintInfo._strMerchNameOnly = MerchName; //fill up string to use it in QR as needed Merch name only without Address //EMAD--171220--
		AppComponents::getInstance()->getConfig()->get(config::CONFIG_MERCHANT_MERCHANT_ADDRESS, MerchAddress);
		AppComponents::getInstance()->getConfig()->get(config::CONFIG_MERCHANT_CITY, MerchCity);
		AppComponents::getInstance()->getConfig()->get(config::CONFIG_MERCHANT_COUNTRY_AMEX, MerchCountry);
		MerchCity = MerchCity + " " + MerchCountry;
		MerchName+="\n"+MerchAddress+"\n"+MerchCity;

		_merchantPrintInfo._strName = MerchName;
        //get terminal id
		m_pTxnDataCtr->GetDataString(TAG_ACQ_M_TID, _merchantPrintInfo._strTID);

		m_pTxnDataCtr->GetDataString(TAG_UPG_TerminalId, _merchantPrintInfo._str_QR_TID);
		//merchant id
		m_pTxnDataCtr->GetDataString(TAG_ACQ_M_MID, _merchantPrintInfo._strMID);

		m_pTxnDataCtr->GetDataString(TAG_UPG_MerchantId, _merchantPrintInfo._str_QR_MID);


		//Merchant name
		/*std::string MerchName;
		tagStat = m_pTxnDataCtr->GetDataString(TAG_UPG_MName, MerchName);
		if(tagStat == transaction::TAG_FOUND)
		{
			_merchantPrintInfo._strName = MerchName;
		}*/

		//Transaction time
		std::string lStr_dateTime;
		m_pTxnDataCtr->GetDataString(TAG_UPG_DateTimeLocalTrxn, lStr_dateTime);

		if(lStr_dateTime.length()==12){
			int IData_year,IData_mon,IData_day,IData_hour,IData_min,IData_sec=0;
			std::sscanf(lStr_dateTime.c_str(),"%2d%2d%2d%2d%2d%2d",&IData_year,&IData_mon,&IData_day,&IData_hour,&IData_min,&IData_sec);


		tm ltm;
		ltm.tm_year=(IData_year+2000)-1900;
		ltm.tm_mon=IData_mon-1;
		ltm.tm_mday=IData_day;
		ltm.tm_hour=IData_hour;
		ltm.tm_min=IData_min;
		ltm.tm_sec=IData_sec;
		FormatDateTime(&ltm);
		}

/*
		//Software version
		utility::component_info::getVersion(NULL, _merchantPrintInfo._strSWVersion,
			utility::component_info::vcSoftwareVersion);

*/
//////////////////////////////////////////////////////////////////////////
	}
}
bool UPGTransactionReceipt::CreateNewReport()
{
	_view = new PrinterView(_HTMLFile);

	if(_view == NULL)
	{
		LOGF_ERROR("Failed to create a Printer view object (out of memory?)");
		return false;
	}

	return true;
}

bool UPGTransactionReceipt::OnBeforeBuild()
{

	return true;
}

bool UPGTransactionReceipt::OnAfterBuild()
{
	_view->setAsyncMode(true);

	return true;
}

void UPGTransactionReceipt::BuildMerchantDetails()
{

	_view->SetMerchantInfo(&_merchantPrintInfo);
}
void UPGTransactionReceipt::BuildFinacialDetails()
{

	int lTrxID;
	 m_pTxnDataCtr->GetDataInt(TAG_TXN_TRN_TYPE,lTrxID);


	transaction::TagStatus tagStat = transaction::TAG_NOTFOUND;
	long txnInfo = 0;
	m_pTxnDataCtr->GetDataLong(TAG_TXN_INFO, txnInfo);
	int txnStatus = common::UNKNOWN;
	m_pTxnDataCtr->GetDataInt(TAG_TXN_TRN_STATUS,txnStatus);
    std::string strData;
    //////////////////////////////////////////////////////////////////////////
    if(lTrxID!= common::UPG_REFUND){
    strData.clear();
	m_pTxnDataCtr->GetDataString(TAG_UPG_QR_TXN_SystemReference, strData);
    if(strData.length()){
	_view->SetSysRef(strData);
   }
    }
    ///////////////////////////////////////////////////////////////////////////
	 strData.clear();
     m_pTxnDataCtr->GetDataString(TAG_UPG_PaidThrough, strData);
     if(strData.length()){
	 _view->SetPaidThrough(strData);
     }
	//////////////////////////////////////////////////////////////////////////
	 strData.clear();
     m_pTxnDataCtr->GetDataString(TAG_UPG_Payer, strData);
     if(strData.length()){
    	 //need to mask
    	 std::string lMaskedPayerNum;
    	 lMaskedPayerNum=strData.substr(0,5);
    	 lMaskedPayerNum+="***";
    	 lMaskedPayerNum+=strData.substr(5+3);
     _view->SetPayerNum(lMaskedPayerNum);
     }
	//////////////////////////////////////////////////////////////////////////
		strData.clear();

		_view->SetEnrtryMode("UPG");

	///////////////////////////////////////////////////////////////////////////
    if(lTrxID!= common::UPG_REFUND){
	 strData.clear();
	 m_pTxnDataCtr->GetDataString(TAG_UPG_SystemReference, strData);
	    if(strData.length()){
	 _view->SetRef(strData);
	    }
	 }
    ///////////////////////////////////////////////////////////////////////////
  //  if(lTrxID!= common::UPG_REFUND){ //adding Payer name even if in case of refund //--EMAD--171220--
	 strData.clear();
	 m_pTxnDataCtr->GetDataString(TAG_UPG_PayerName, strData);
	 if(strData.length())
	 {_view->SetPayerName(strData);}
    //}
	 ///////////////////////////////////////////////////////////////////////////
	 strData.clear();
	 m_pTxnDataCtr->GetDataString(TAG_UPG_NetworkReference, strData);
	 if(strData.length())
	 {
		 std::string lTrxID;
		/*if((strData.length()-1)>strData.find_last_of("-"))
		lTrxID=strData.substr(strData.find_last_of("-")+1);
		else
			lTrxID=strData;*/
		 lTrxID = strData.substr(strData.length()-6,6);
		 _view->SetMeezaTRXID(lTrxID);
	 }
//////////////////////////////////////////////////////////////////////////////////////////////
	 if(lTrxID!= common::UPG_REFUND){ //adding Refund Ref NUmber //EMAD--171220--
	 strData.clear();
		 m_pTxnDataCtr->GetDataString(TAG_UPG_QR_TXN_SysRef_ToRefund, strData);
		    if(strData.length()){
		 _view->SetToRefund(strData);
		    }
	 }
/////////////////////////////////////////////////////////////////////////////////////////////
	 if(lTrxID == common::UPG_REFUND){ //adding Refund Ref NUmber //EMAD--171220--
		 strData.clear();
			 m_pTxnDataCtr->GetDataString(TAG_UPG_QR_TXN_Orginal_SysRef, strData);
			    if(strData.length()){
			 _view->SetOrginalRefID(strData);
			    }
		 }
////////////////////////////////////////////////////////////////////////////////////////////
	 if(lTrxID == common::UPG_REFUND){ //adding Refund Ref NUmber //EMAD--171220--
			 strData.clear();
				 m_pTxnDataCtr->GetDataString(TAG_UPG_SystemReference, strData);
				    if(strData.length()){
				 _view->SetRefundRefID(strData);
				    }
			 }
///////////////////////////////////////////////////////////////////////////////////////////
		 if(lTrxID == common::UPG_REFUND){
			 _view->SetRefFalse();
			 _view->SetToRefundFalse();
		 }
		 else
		 {
			 _view->SetOrginalRefIDFalse();
			 _view->SetRefundRefIDFalse();
		 }
////////////////////////////////////////////////////////////////////////////////////////////
	/*	 strData.clear();
		 m_pTxnDataCtr->GetDataString(TAG_UPG_IsPaid, strData);
		 if(strData!="true")
		 {
			 m_pTxnDataCtr->SetDataString(TAG_TXN_TRN_NAME, tr(UI_STR_QR_Plz_Inq_again_ar));
			 _view->SetToRefundFalse();
			 _view->SetPayerNameFalse();
			 _view->SetPayerNumFalse();
			 _view->SetDigtalRefIDfalse();

		 }*/ //--EMAD--180321-- for prinintg in case timeout or connection fail


	/* if(lTrxID == common::UPG_REFUND){ //showing both payer name&mob number //--EMAD--171220--
		 _view->SetPayerNameFalse();
		 _view->SetPayerNumFalse();
	 }*/

	 if(_bIsMerchantCopy)
	{
		 DBGF_TRACE("BuildTransactionDetails :PrintOfflineReport 1_2");
		 _view->SetMerchantCustCopyIndicator(true);
	 }
	 else
	 {
		 DBGF_TRACE("BuildTransactionDetails :PrintOfflineReport 1_3");
		 _view->SetMerchantCustCopyIndicator(false);
	 }
}
void UPGTransactionReceipt::BuildTransactionDetails()
{


//////////////////////////////////////////////////////////////////////////
    //_view->SetMerchantCustCopyIndicator(true);

	PrinterViewController::BuildTransactionDetails();
}

void UPGTransactionReceipt::BuildTransactionTotals(){

	transaction::TagStatus tagStat = transaction::TAG_NOTFOUND;

	std::stringstream ss;

    std::string lData;
    common::Amount totalAmt;
	tagStat = m_pTxnDataCtr->GetDataString(TAG_UPG_AmountTrxn, lData);


	if(tagStat == transaction::TAG_FOUND)
	{
		totalAmt.SetValue(lData);
		unsigned long long lIntTotalAmt=0ULL;
		totalAmt.GetValue(lIntTotalAmt);

	    std::string totalMsg;
	    m_pTxnDataCtr->GetDataString(TAG_TXN_CURRENCY_NAME, totalMsg);
	    totalMsg  = tr2(UI_STR_TOTAL_AMT) + " " + totalMsg;
		_view->SetTotal1(totalMsg, totalAmt.GetFormattedValue(common::Amount::PREFIX_CURR_SYMBOL));

	}

}
void UPGTransactionReceipt::SetTransactionReceiptStatusTxt()
{
	 long txnInfo = 0L;
	 int lTrxStatus=common::DECLINED;
	 int lHostDec=HOST_DECLINED;
	 int lTrxID=-1;
	 std::string lPaiedThrough;
     m_pTxnDataCtr->GetDataString(TAG_UPG_PaidThrough, lPaiedThrough);

	 m_pTxnDataCtr->GetDataInt(TAG_TXN_HOST_DECISION, lHostDec);
	 m_pTxnDataCtr->GetDataInt(TAG_TXN_TRN_STATUS,lTrxStatus);
	 m_pTxnDataCtr->GetDataLong(TAG_TXN_INFO, txnInfo);

	   std::string ReceiptStatusTXT;

	   m_pTxnDataCtr->GetDataInt(TAG_TXN_TRN_TYPE,lTrxID);

	if(common::APPROVED==lTrxStatus)
	{
		if(lTrxID== common::UPG_CHCKPAYMENT)
		{
			ReceiptStatusTXT=tr(UI_STR_QR_SALE_APPROVED_ar);
		}
		else if(lTrxID== common::UPG_REFUND)
		{
			ReceiptStatusTXT=tr(UI_STR_QR_SALE_APPROVED_ar);
		}
	   //Translation::setLocale(1);
	   //ReceiptStatusTXT+="\r\n";
	   //ReceiptStatusTXT+=//tr(UI_STR_TRAN_APPROVED);
	   //Translation::setLocale(0);
	}
	else
	{
		ReceiptStatusTXT=tr(UI_STR_TRAN_DECLINED);
		if((txnInfo&TXN_INFO_COMPLETED_ONLINE)&&
		   (txnInfo&TXN_INFO_HOST_DECLINED)&&
		   (HOST_DECLINED==lHostDec))
		{
			 ReceiptStatusTXT+= tr(UI_STR_QR_SALE_DECLINED_ar);
		}
		else
		{
			ReceiptStatusTXT+= tr(UI_STR_QR_SALE_DECLINED_ar);
		}
	   //Translation::setLocale(1);
	  // ReceiptStatusTXT+="\r\n";
	   //ReceiptStatusTXT+=tr(UI_STR_TRAN_DECLINED);
	   //Translation::setLocale(0);
	}
   m_pTxnDataCtr->SetDataString(TAG_TXN_RECEIPT_STATUS_TEXT, ReceiptStatusTXT);

}
void UPGTransactionReceipt::BuildTransactionResult(){
	SetTransactionReceiptStatusTxt();
	std::string statusText = "";
	std::string statusAdditionalText = "";

	m_pTxnDataCtr->GetDataString(TAG_TXN_RECEIPT_STATUS_TEXT, statusText);
	m_pTxnDataCtr->GetDataString(TAG_TXN_RECEIPT_ADDITIONAL_STATUS_TEXT, statusAdditionalText);

//	if(statusText.empty())
//	{
//	   statusText=tr(UI_STR_TRAN_DECLINED);
//	   Translation::setLocale(1);
//	   statusText+="\r\n";
//	   statusText+=tr(UI_STR_TRAN_DECLINED);
//	   Translation::setLocale(0);
//
//	}
	if(!statusText.empty())
	_view->SetTransactionRes1(statusText);
//	if(statusAdditionalText.empty())
//	{
//		statusAdditionalText=tr(UI_STR_TRAN_DECLINED);
//	}
	//if(!statusAdditionalText.empty())
		//_view->SetTransactionRes2(statusAdditionalText);
}

void UPGTransactionReceipt::BuildFooter(){
		if(!_showFooter)
			return;

		PrinterViewController::BuildFooter();

		std::string footer;

		//transaction::TagStatus tagStat = m_pTxnDataCtr->GetDataString(TAG_TXN_RECEIPT_FOOTER, footer);
		/*if(tagStat != transaction::TAG_FOUND)
		{
			return;
		}*/

		//utility::replaceStringInPlace(footer, "/", "\n");
//	    _view->SetFooter(footer);
		//int txnStatus = common::UNKNOWN;
		//m_pTxnDataCtr->GetDataInt(TAG_TXN_TRN_STATUS,txnStatus);
		//if(common::APPROVED==txnStatus){
			_view->SetCustomerDisclaimer1(tr2(UI_STR_CUSTOMER_DISCLAIMER_QR));
		//}
	   _view->SetCustomerDisclaimer2("******* THANK YOU *******");
};
