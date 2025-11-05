/*
 * FinancialTransactionReceipt.cpp
 *
 *  Created on: June 11, 2014
 *      Author: Artak Galstyan
 */

#ifdef _VRXEVO
#include <svc_net.h>
#endif
#include "Framework\AppComponents\Acquirer\IAcquirer.h"
#include <stdio.h>
#include <stdlib.h>
#include <iostream>
#include <string>
#include <sstream>
#include <iomanip>
#include <log/liblog.h>
#include "Framework\Presentation\UI\Translation.h"
#include "FinancialTransactionReceipt.h"
#include "Framework\Core\Shared\TransactionTags.h"
#include "Framework\Core\Shared\TransactionInfo.h"
#include "Framework\Core\Card\CardTags.h"
#include "Framework\AppComponents\Acquirer\AcquirerTags.h"
#include "Framework\Core\Utilities\string_utils.h"
#include "Framework\Core\Shared\Amount.h"
#include "Framework\Presentation\Controllers\StatusVC.h"
#include "Framework/AppComponents/Config/keys_config.h"
#include "Framework\AppComponents\AppComponents.h"
#include <bitset>
FinancialTransactionReceipt::FinancialTransactionReceipt(std::string aHTMLFile)
{
	_HTMLFile=aHTMLFile;
	Reset();
}

FinancialTransactionReceipt::~FinancialTransactionReceipt()
{
   
}

void FinancialTransactionReceipt::Reset()
{
	_CashTotal = "";
	_CurrencyTotal = "";
	_bInsertSignLine = false;
	_bIsMerchantCopy = true;
	_bDisableTxnResultDisplay = false;
	_bDisableReceiptTypeBanner = false;
	_bDisplayProgress = true;
	_bIsDuplicateCopy = false;
}

void FinancialTransactionReceipt::SetCashTotal(std::string strAmt) 
{ 
	_CashTotal = strAmt; 
}

void FinancialTransactionReceipt::SetCurrencyTotal(std::string strAmt) 
{ 
	_CurrencyTotal = strAmt; 
}

void FinancialTransactionReceipt::InsertSignLine()
{
	_bInsertSignLine = true;
}

void FinancialTransactionReceipt::SetDisplayTxnResultOption(bool bOption)
{
	_bDisableTxnResultDisplay = !bOption;
}

void FinancialTransactionReceipt::SetPrintReceiptTypeBanner(bool bOption)
{
	_bDisableReceiptTypeBanner = !bOption;
}

void FinancialTransactionReceipt::SetDisplayProgress(bool bOption)
{
	_bDisplayProgress = bOption;
}

//////////////////////////////////////////////////////////////////////////
//overrides
bool FinancialTransactionReceipt::CreateNewReport()
{
	long receiptInfo = 0;
	m_pTxnDataCtr->GetDataLong(TAG_TXN_RECEIPT_INFO, receiptInfo);
	
	DBGF_TRACE("FTR::CreateNewReport() TxnInfo: %x", receiptInfo);
	
	_view = new PrinterView(_HTMLFile);

	if(_view == NULL)
	{
		LOGF_ERROR("Failed to create a Printer view object (out of memory?)");
		return false;
	}

	return true;
}

bool FinancialTransactionReceipt::OnBeforeBuild()
{
    long receiptInfo = 0;
    m_pTxnDataCtr->GetDataLong(TAG_TXN_RECEIPT_INFO, receiptInfo);

    common::Amount tipAmt;
	transaction::TagStatus tagStat = m_pTxnDataCtr->GetDataAmount(TAG_TXN_TIP_AMOUNT, tipAmt);
	if(tagStat == transaction::TAG_FOUND)
	{
		if(tipAmt > (long long)0L)
		{
			std::string strServerID;
			tagStat = m_pTxnDataCtr->GetDataString(TAG_TXN_SERVER_ID, strServerID);
			if(tagStat == transaction::TAG_FOUND && !strServerID.empty())
			{
				_view->SetServerID(strServerID);
			}

		}
	}

	return true;
}

bool FinancialTransactionReceipt::OnAfterBuild()
{
	_view->setAsyncMode(true);

	return true;
}

void FinancialTransactionReceipt::BuildMerchantDetails()
{
	long txnInfo = 0;
	m_pTxnDataCtr->GetDataLong(TAG_TXN_INFO, txnInfo);

	int nUserID = 0;
	if((m_pTxnDataCtr->GetDataInt(TAG_TXN_USER_ID, nUserID) == transaction::TAG_FOUND) && (nUserID > 0))
	{
		std::stringstream ss;
		ss << std::setw(2) << std::setfill('0') << nUserID;
		_merchantPrintInfo._strUserID = ss.str();
	}

	PrinterViewController::BuildMerchantDetails();
}
void FinancialTransactionReceipt::BuildFinacialDetails()
{


	transaction::TagStatus tagStat = transaction::TAG_NOTFOUND;
	long txnInfo = 0;
	m_pTxnDataCtr->GetDataLong(TAG_TXN_INFO, txnInfo);
	int txnStatus = common::UNKNOWN;
	m_pTxnDataCtr->GetDataInt(TAG_TXN_TRN_STATUS,txnStatus);
    std::string strData;
    //////////////////////////////////////////////////////////////////////////
    //123456...123
        if (GetMaskedCardNum(m_pTxnDataCtr, strData))
        {
        	_view->SetCardNum(strData);

        }
        strData.clear();
        if(GetMaskedExpiryDate(m_pTxnDataCtr, strData))
        {
        	std::string cardname;
        	//GetCardLabel(m_pTxnDataCtr, cardname);

        	m_pTxnDataCtr->GetDataString(TAG_CARD_LABEL, cardname);
            _view->SetCadrName_Exp(cardname,strData);
        }
    ///////////////////////////////////////////////////////////////////////////
	//Authcode

    	if(common::APPROVED==txnStatus)
    	{
			strData.clear();
			transaction::TagStatus tagStat = m_pTxnDataCtr->GetDataString(TAG_ACQ_M_AUTH_CODE, strData);
			if(tagStat == transaction::TAG_FOUND)
			{
				if(!strData.empty())
					_view->SetAuthCode(tr2(UI_STR_AUTHID), strData);
			}
    	}
        //////////////////////////////////////////////////////////////////////////
      	///MPGS  trx ID
        	strData.clear();
        	tagStat=m_pTxnDataCtr->GetDataString(TAG_ACQ_MPGS_TRXID,strData);
        	if(tagStat==transaction::TAG_FOUND)
        	{
        		if(!strData.empty())
        		{
        			_view->SetMPGSTrxID(strData);
        		}
        	}
    //////////////////////////////////////////////////////////////////////////
    	///MPGS  ORder ID
    	strData.clear();
    	tagStat=m_pTxnDataCtr->GetDataString(TAG_ACQ_MPGS_OrderId,strData);
    	if(tagStat==transaction::TAG_FOUND)
    	{
    		if(!strData.empty())
    		{
    			_view->SetMPGSOrderID(strData);
    		}
    	}
    	//--EMAD--290822--
	//////////////////////////////////////////////////////////////////////////
		///MPGS  RCPT NO
		strData.clear();
		tagStat=m_pTxnDataCtr->GetDataString(TAG_ACQ_MPGS_RCPTNO,strData);
		if(tagStat==transaction::TAG_FOUND)
		{
			if(!strData.empty())
			{
				_view->SetMPGSRcptNO(strData);
			}
		}
	//////////////////////////////////////////////////////////////////////////
		///MPGS  BATCH NO
		strData.clear();
		tagStat=m_pTxnDataCtr->GetDataString(TAG_ACQ_MPGS_BATCHNO,strData);
		if(tagStat==transaction::TAG_FOUND)
		{
			if(!strData.empty())
			{
				_view->SetMPGSBatchNo(strData);
			}
		}
	//////////////////////////////////////////////////////////////////////////
	//VISA => SWIPE
		strData.clear();

		if(GetCardLabel(m_pTxnDataCtr, strData))
		{
		    int nCardEntryMode = 0;
			tagStat = m_pTxnDataCtr->GetDataInt(TAG_CARD_ENTRY_MODE, nCardEntryMode);
			if(tagStat == transaction::TAG_FOUND)
			{
				GetEntryModeStr((card::ICard::CardEntryMode)nCardEntryMode, strData);
				_view->SetEnrtryMode(strData);
			}
		}

	///////////////////////////////////////////////////////////////////////////
    ///card holder name


		strData.clear();
    	tagStat = m_pTxnDataCtr->GetDataString(TAG_CARD_5F20_CARD_HOLDER_NAME, strData);
    	if(tagStat == transaction::TAG_FOUND)
    	{
    		if(!strData.empty())
    			_view->SetCardHolderName(strData);
    	}


    	strData.clear();
		tagStat = m_pTxnDataCtr->GetDataString(TAG_TXN_INSTALLMENT_FEES, strData);
		std::string name ="";
		 m_pTxnDataCtr->GetDataString(TAG_TXN_INSTALLMENT_NAME, name);
		if(tagStat == transaction::TAG_FOUND)
		{
			if(!strData.empty())
				_view->SetInstallmentName("Campagin Name: " + name + " "+strData);
		}

		strData.clear();
		tagStat = m_pTxnDataCtr->GetDataString(TAG_TXN_INSTALLMENT_PERIOD, strData);
		if(tagStat == transaction::TAG_FOUND)
		{
			if(!strData.empty())
				_view->SetInstallmentPeriod("Installment NO: " + strData + " Months");
		}

		strData.clear();
		tagStat = m_pTxnDataCtr->GetDataString(TAG_TXN_INSTALLMENT_CANCEL_FEES, strData);
		if(tagStat == transaction::TAG_FOUND)
		{
			if(!strData.empty() && strData != "0")
				_view->SetInstallmentCancellationFees("Cancellation Fees: " + strData + "%");
		}



	///////////////////////////////////////////////////////////////////////////
	//disclaimer1 in approved transactions only


    	if(common::APPROVED==txnStatus)
    	{
    		int txnType = common::UNDEFINED;
    		m_pTxnDataCtr->GetDataInt(TAG_TXN_TRN_TYPE, txnType);
    		if(txnType == common::PURCHASE){
    			int isDCC = 0;
				m_pTxnDataCtr->GetDataInt(TAG_TXN_IS_DCC, isDCC);
    			    if(isDCC == 1){
    			    	_view->SetCustomerDisclaimer1("");
						_view->SetCustomerDisclaimer2("******* THANK YOU *******");
    			    }else{

    			    	 if(_bIsMerchantCopy){
    			    		 _view->SetCustomerDisclaimer1("");
							_view->SetCustomerDisclaimer2("******* THANK YOU *******");
    			    	 }else{
    			    		 _view->SetCustomerDisclaimer1(tr2(UI_STR_CUSTOMER_DISCLAIMER1));
    			    		 _view->SetCustomerDisclaimer2(tr2(UI_STR_CUSTOMER_DISCLAIMER2));
    			    	 }

    			    }
    		}else if(txnType == common::INSTALLMENT){
				string adminFees="0";
				m_pTxnDataCtr->GetDataString(TAG_TXN_INSTALLMENT_ADMIN_FEES,adminFees);

				if(adminFees !="0"){

//					_view->SetCustomerDisclaimer1(tr2(UI_STR_CUSTOMER_DISCLAIMER_INSTALLMENT)+" "+tr2(UI_STR_CUSTOMER_DISCLAIMER_ADMIN_FEES_DISCLAIMER_INSTALLMENT));
					_view->SetCustomerDisclaimer1("Admin fees will be applied.\ndetails will follow in an SMS shortly");
				}
				else{
					_view->SetCustomerDisclaimer1(tr2(UI_STR_CUSTOMER_DISCLAIMER_INSTALLMENT));

				}
				_view->SetCustomerDisclaimer2("******* THANK YOU *******");
    		}
    		else{
    			_view->SetCustomerDisclaimer1("");
    			_view->SetCustomerDisclaimer2("******* THANK YOU *******");
    		}

    	}



	_view->SetDuplicate(_bIsDuplicateCopy);

}
void FinancialTransactionReceipt::BuildTransactionDetails()
{
	SearchTransactionTags(); 

//////////////////////////////////////////////////////////////////////////
    if( !_bDisableReceiptTypeBanner)
    {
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

	PrinterViewController::BuildTransactionDetails();
}

void FinancialTransactionReceipt::SearchTransactionTags()
{
    int nCardEntryMode = 0;
	transaction::TagStatus tagStat = transaction::TAG_NOTFOUND;

////////////////////////////////////////////////////////////////////////////
//VISA => SWIPE
	std::string strCardLabel;

	if(GetCardLabel(m_pTxnDataCtr, strCardLabel))
	{
        tagStat = m_pTxnDataCtr->GetDataInt(TAG_CARD_ENTRY_MODE, nCardEntryMode);
        if(tagStat == transaction::TAG_FOUND)
        {
            std::string strEntryMode;
            GetEntryModeStr((card::ICard::CardEntryMode)nCardEntryMode, strEntryMode);

//            _view->AddTransactionItem(strCardLabel, strEntryMode);
        }
	}
////////////////////////////////////////////////////////////////////////////
////123456...123
//	std::string strMaskedPan;
//    if (GetMaskedCardNum(m_pTxnDataCtr, strMaskedPan))
//    {
//        std::string strExpiryDate;
//
//        strExpiryDate.clear();
//        GetMaskedExpiryDate(m_pTxnDataCtr, strExpiryDate);
//
//        _view->AddTransactionItem(strMaskedPan, strExpiryDate);
//    }
/////////////////////////////////////////////////////////////////////////////
/////card holder name
//
//
//    std::string strCardHolderName;
//	tagStat = m_pTxnDataCtr->GetDataString(TAG_CARD_5F20_CARD_HOLDER_NAME, strCardHolderName);
//	if(tagStat == transaction::TAG_FOUND)
//	{
//		if(!strCardHolderName.empty())
//			_view->AddTransactionItem(strCardHolderName," ");
//	}
////////////////////////////////////////////////////////////////////////////
////ACCOUNT=>SAVINGS
//
//	unsigned char cAcc = 0;
//	tagStat = m_pTxnDataCtr->GetDataChar(TAG_TXN_ACCOUNT_TYPE, cAcc);
//	if(tagStat == transaction::TAG_FOUND)
//	{
//		std::string strAccountType;
//		GetAccountTypeStr((common::AccountType)cAcc, strAccountType);
//
//		_view->AddTransactionItem(tr2(UI_STR_ACCOUNT), strAccountType);
//	}
//
////////////////////////////////////////////////////////////////////////////
////APPROVAL CODE
//
//	std::string strApprovalCode;
//	tagStat = m_pTxnDataCtr->GetDataString(TAG_ACQ_M_AUTH_CODE, strApprovalCode);
//	if(tagStat == transaction::TAG_FOUND)
//	{
//		if(!strApprovalCode.empty())
//			_view->AddTransactionItem(tr2(UI_STR_AUTHID), strApprovalCode);
//	}

	 std::string strCVM;
	 long txnInfo = 0L;

	unsigned char pinStatus=0;
	 m_pTxnDataCtr->GetDataLong(TAG_TXN_INFO, txnInfo);

	 m_pTxnDataCtr->GetDataChar(TAG_TXN_PIN_STATUS, pinStatus);
	if ((txnInfo & TXN_INFO_CVM_OFFLINE_PIN  )&&(pinStatus == common::PIN_PROMPTED_AND_ENTERED))
	{
		_view->AddTransactionItem(tr2(UI_STR_OFFLINEPIN_VERIFIED), "");
	}
	else if((txnInfo & TXN_INFO_CVM_ONLINE_PIN)&&(pinStatus == common::PIN_PROMPTED_AND_ENTERED))
	{
		_view->AddTransactionItem(tr2(UI_STR_ONLINEPIN_ENTERED), "");
	}
	/*ahme*/

//////////////////////////////////////////////////////////////////////////
//REFERENCE

	std::string strReference;
	tagStat = m_pTxnDataCtr->GetDataString(TAG_ACQ_M_RRN, strReference);
	if(tagStat == transaction::TAG_FOUND)
	{
		if(!strReference.empty())
			_view->AddTransactionItem(tr2(UI_STR_REFERENCE), strReference);
	}

////////////////////////////////////////////////////////////////////////////
////MIGS transaction VPC_TRANSNO
//
//	std::string strVPC_TRANSNO;
//	tagStat = m_pTxnDataCtr->GetDataString(TAG_TXN_MIGS_TXN_NO, strVPC_TRANSNO);
//	if(tagStat == transaction::TAG_FOUND)
//	{
//		if(!strVPC_TRANSNO.empty())
//			_view->AddTransactionItem(tr2(UI_STR_MIGS_TXN_NO), strVPC_TRANSNO);
//	}
////////////////////////////////////////////////////////////////////////////
////MIGS transaction VPC_BATCHNO
//	std::string strVPC_BATCHNO;
//	tagStat = m_pTxnDataCtr->GetDataString(TAG_TXN_MIGS_BATCH_NO, strVPC_BATCHNO);
//	if(tagStat == transaction::TAG_FOUND)
//	{
//		if(!strVPC_BATCHNO.empty())
//			_view->AddTransactionItem(tr2(UI_STR_MIGS_BATCH_NO), strVPC_BATCHNO);
//	}
////////////////////////////////////////////////////////////////////////////
////MIGS transaction VPC_RECEIPTNO
//	std::string strVPC_RECEIPTNO;
//	tagStat = m_pTxnDataCtr->GetDataString(TAG_TXN_MIGS_RCPT_NO, strVPC_RECEIPTNO);
//	if(tagStat == transaction::TAG_FOUND)
//	{
//		if(!strVPC_RECEIPTNO.empty())
//			_view->AddTransactionItem(tr2(UI_STR_MIGS_RECPT_NO), strVPC_RECEIPTNO);
//	}
////////////////////////////////////////////////////////////////////////////
//EMV data
	//long txnInfo = 0L;
	m_pTxnDataCtr->GetDataLong(TAG_TXN_INFO, txnInfo);
	card::ICard::CardEntryMode entryMode = (card::ICard::CardEntryMode)nCardEntryMode;
	if(((entryMode == card::ICard::CONTACT) && !(txnInfo & TXN_INFO_EARLY_EMV)) || ((entryMode == card::ICard::CTLS) && !(txnInfo & TXN_INFO_CTLS_MSD)))
	{
		std::string strPrintVal;

		std::string strAID;


		tagStat = m_pTxnDataCtr->GetDataString(TAG_CARD_84_DEDICATED_FILE_NAME, strAID);
		if(tagStat == transaction::TAG_FOUND)
		{
			strPrintVal = utility::bytes_to_hex((const unsigned char *)strAID.c_str(), strAID.length());
			_view->AddEMVItem(tr2(UI_STR_AID), strPrintVal);
		}
		strAID.clear();

		tagStat = m_pTxnDataCtr->GetDataString(TAG_CARD_APPL_NAME, strAID);
		if(tagStat == transaction::TAG_FOUND)
		{
			_view->AddEMVItem(tr2(UI_STR_APP_NAME), strAID);
		}


		std::string strTSI;
		tagStat = m_pTxnDataCtr->GetDataString(TAG_CARD_9B_TSI, strTSI);
		if(tagStat == transaction::TAG_FOUND)
		{
			strPrintVal = utility::bytes_to_hex((const unsigned char *)strTSI.c_str(), strTSI.length());
			_view->AddEMVItem(tr2(UI_STR_TSI), strPrintVal);
		}
		std::string strTVR;
		tagStat = m_pTxnDataCtr->GetDataString(TAG_CARD_95_TVR, strTVR);
		if(tagStat == transaction::TAG_FOUND)
		{
			strPrintVal = utility::bytes_to_hex((const unsigned char *)strTVR.c_str(), strTVR.length());
			_view->AddEMVItem(tr2(UI_STR_TVR), strPrintVal);
		}

		std::string strCVMRes;
		tagStat = m_pTxnDataCtr->GetDataString(TAG_CARD_9F34_CVM_RES, strCVMRes);
		if(tagStat == transaction::TAG_FOUND)
		{
			strPrintVal = utility::bytes_to_hex((const unsigned char *)strCVMRes.c_str(), strCVMRes.length());
			_view->AddEMVItem("CVM Result: ", strPrintVal);
		}
//
//		std::string strAAC;
//		tagStat = m_pTxnDataCtr->GetDataString(TAG_CARD_9F26_CRYPTOGRAM, strAAC);
//		if(tagStat == transaction::TAG_FOUND)
//		{
//			strPrintVal = utility::bytes_to_hex((const unsigned char *)strAAC.c_str(), strAAC.length());
//
//			std::string strKey;
//			std::string strCID;
//			tagStat = m_pTxnDataCtr->GetDataString(TAG_CARD_9F27_CID, strCID);
//			if(tagStat == transaction::TAG_FOUND)
//			{
//				unsigned char CID = (unsigned char) strCID[0] & 0xC0; // Bit 8 and 7 indicates the result
//				switch (CID)
//				{
//					case common::TC:
//						strKey = tr2(UI_STR_TC);
//						break;
//
//					case common::ARQC:
//						strKey = tr2(UI_STR_ARQC);
//						break;
//
//					case common::AAC:
//						strKey = tr2(UI_STR_AAC);
//						break;
//
//					default:
//						DBGF_TRACE("Invalid CID %d", CID);
//						break;
//				}
//			}
//			_view->AddEMVItem(strKey, strPrintVal);
//
//		}
//
//
//		int txnStatus = common::APPROVED;
//		m_pTxnDataCtr->GetDataInt(TAG_TXN_TRN_STATUS, txnStatus);
//
//		if(txnStatus == common::DECLINED)
//		{
//			std::string strTSI;
//			tagStat = m_pTxnDataCtr->GetDataString(TAG_CARD_9B_TSI, strTSI);
//			if(tagStat == transaction::TAG_FOUND)
//			{
//				strPrintVal = utility::bytes_to_hex((const unsigned char *)strTSI.c_str(), strTSI.length());
//				_view->AddEMVItem(tr2(UI_STR_TSI), strPrintVal);
//			}
//
//			std::string strTVR;
//			tagStat = m_pTxnDataCtr->GetDataString(TAG_CARD_95_TVR, strTVR);
//			if(tagStat == transaction::TAG_FOUND)
//			{
//				strPrintVal = utility::bytes_to_hex((const unsigned char *)strTVR.c_str(), strTVR.length());
//				_view->AddEMVItem(tr2(UI_STR_TVR), strPrintVal);
//			}
//		}


	}


}

bool FinancialTransactionReceipt::GetMaskedCardNum(transaction::GenericDataContainer *pTxnDataCtr, std::string &strOut)
{

	transaction::TagStatus tagStat = transaction::TAG_NOTFOUND;

	std::string strCardNum;
	tagStat = pTxnDataCtr->GetDataString(TAG_CARD_PAN, strCardNum);

	if(tagStat != transaction::TAG_FOUND){
		LOGF_ERROR("GetMaskedCardNum()::TAG_CARD_PAN not found");
		return false;
	}

	if(strCardNum.length() > 31 || strCardNum.length() < 3){
		LOGF_ERROR("GetMaskedCardNum():: invalid cardnum length %d", strCardNum.length());
		return false;
	}

	std::string strMask;

	if(_bIsMerchantCopy){
		AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_TERMINAL_MERCH_MASK), strMask);
	}else{
		AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_TERMINAL_CUST_MASK), strMask);
	}

	for(int i = (strMask[0]- '0'); i < strCardNum.length()-(strMask[1]- '0'); ++i)
	{
		strCardNum[i] ='*';
	}
	strOut = strCardNum;
	return true;
}

bool FinancialTransactionReceipt::GetMaskedExpiryDate(transaction::GenericDataContainer *pTxnDataCtr, std::string &strOut)
{
    transaction::TagStatus tagStat = transaction::TAG_NOTFOUND;

    std::string strExpirationDateYYMM;
    tagStat = pTxnDataCtr->GetDataString(TAG_CARD_EXPIRY_DATE, strExpirationDateYYMM);
    if((tagStat != transaction::TAG_FOUND) || (strExpirationDateYYMM.length() != 4))
    {
        LOGF_ERROR("GetMaskedCardNum()::TAG_CARD_EXPIRY_DATE not found");
        return false;
    }

    std::string strMask;

	if(_bIsMerchantCopy){
		AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_TERMINAL_MERCH_MASK), strMask);
	}else{
		AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_TERMINAL_CUST_MASK), strMask);
	}

    //bool maskExpiryDate = false;
    //tagStat = pTxnDataCtr->GetDataBool(TAG_TXN_MASK_EXPIRY_DATE, maskExpiryDate);
    if(/*(tagStat == transaction::TAG_FOUND) && maskExpiryDate*/ strMask[2]=='1')
    {
    	strOut = "**/**";
        return true;
    }
    else
    {
    DBGF_TRACE("Converting from YYMM to MMYY for the receipt only");
    // take month first as 2 digits started from position 2
    strOut.append(strExpirationDateYYMM, 2, 2);
    // put a stribe in between
    strOut.append("/");
    // take year as 2 digits started from 0
    strOut.append(strExpirationDateYYMM, 0, 2);

    }
    return true;
}

void FinancialTransactionReceipt::BuildTransactionTotals()
{
	transaction::TagStatus tagStat = transaction::TAG_NOTFOUND;

	std::stringstream ss;

    common::Amount baseAmt;
    int isDCC = 0;
    m_pTxnDataCtr->GetDataInt(TAG_TXN_IS_DCC, isDCC);

	std::string rate="",fees="",symbol="";
    if(isDCC == 1){

    	m_pTxnDataCtr->GetDataString(TAG_TXN_DCC_EXCHANGE_RATE, rate);
    	m_pTxnDataCtr->GetDataString(TAG_TXN_DCC_CONV_FEES, fees);
    	m_pTxnDataCtr->GetDataString(TAG_TXN_DCC_CURR_SYMBOL, symbol);

    	std::string localCurrencySymbol="";
    	AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_CURRENCY_NAME, localCurrencySymbol);

    	std::ostringstream oss;
		oss << std::fixed <<  std::setprecision(2) << std::stod(rate);
		rate = oss.str();

		oss.clear();
		oss.str("");
		oss << std::fixed <<  std::setprecision(2) << std::stod(fees);
		fees = oss.str();

    	std::string exchRate = "1.00 "+ localCurrencySymbol+" = "+ rate + " "+ symbol;

    	_view->SetDCC1(exchRate,fees,symbol);
    }

    if(isDCC == 1){
    	tagStat = m_pTxnDataCtr->GetDataAmount(TAG_TXN_BASE_DCC_AMT, baseAmt);
    	//baseAmt.SetCurrencySymbol(symbol);
    	baseAmt.SetSymbol(symbol);
    }
    else
    	tagStat = m_pTxnDataCtr->GetDataAmount(TAG_TXN_BASE_AMT, baseAmt);
	if(tagStat == transaction::TAG_FOUND)
	{

		int txnId = 0;
		m_pTxnDataCtr->GetDataInt(TAG_TXN_TRN_TYPE, txnId);

		int parentTxnType = (int)(common::UNDEFINED);
		tagStat = m_pTxnDataCtr->GetDataInt(TAG_TXN_PARENT_TXN_TYPE, parentTxnType);

		std::string strTotalLabel;
		GetTotalLabelStr((common::TransactionType)txnId, (common::TransactionType)parentTxnType, strTotalLabel);
		
		_view->SetTotal1(strTotalLabel, baseAmt.GetFormattedValue(common::Amount::PREFIX_CURR_SYMBOL));
	}

    common::Amount cashAmt;
	tagStat = m_pTxnDataCtr->GetDataAmount(TAG_TXN_CASHBACK_AMT, cashAmt);
	if(tagStat == transaction::TAG_FOUND)
	{
		if (cashAmt > (long long)0)
		{
			_view->SetTotal2(tr2(UI_STR_TOTAL_CASH), cashAmt.GetFormattedValue(common::Amount::PREFIX_CURR_SYMBOL));
		}
	}

    common::Amount tipAmt;
	tagStat = m_pTxnDataCtr->GetDataAmount(TAG_TXN_TIP_AMOUNT, tipAmt);
	if(tagStat == transaction::TAG_FOUND)
	{
		if(tipAmt > (long long)0)
		{
			_view->SetTotal2(tr2(UI_STR_TIP_AMT), tipAmt.GetFormattedValue(common::Amount::PREFIX_CURR_SYMBOL));
		}
	}

	common::Amount discountAmt;
	tagStat = m_pTxnDataCtr->GetDataAmount(TAG_TXN_DISCOUNT_AMT, discountAmt);
	if(tagStat == transaction::TAG_FOUND)
	{
		if(discountAmt > (long long)0)
		{
			discountAmt.SetValue(std::string("-")+discountAmt.GetValue());
			_view->SetTotal2(tr2(UI_STR_DISCOUNT_AMT), discountAmt.GetFormattedValue(common::Amount::PREFIX_CURR_SYMBOL_AND_SPACE));
		}
	}

    common::Amount totalAmt;
  /*  if(isDCC == 1)
    	tagStat = m_pTxnDataCtr->GetDataAmount(TAG_TXN_TOTAL_DCC_AMT, totalAmt);
    else*/
    	tagStat = m_pTxnDataCtr->GetDataAmount(TAG_TXN_TOTAL_AMT, totalAmt);

	if(tagStat == transaction::TAG_FOUND)
	{
		unsigned long long lIntTotalAmt=0ULL;
		unsigned long long lIntBaseAmt=0ULL;
		totalAmt.GetValue(lIntTotalAmt);
		baseAmt.GetValue(lIntBaseAmt);
		if(lIntTotalAmt!=lIntBaseAmt)
		{
	    std::string totalMsg;
	    m_pTxnDataCtr->GetDataString(TAG_TXN_CURRENCY_NAME, totalMsg);
	    totalMsg  = tr2(UI_STR_TOTAL_CURR) + " " + totalMsg;
		_view->SetTotal3(totalMsg, totalAmt.GetFormattedValue(common::Amount::PREFIX_CURR_SYMBOL));
		}
	}

   if(isDCC == 1){
/*		std::string issuerName ="";
		m_pTxnDataCtr->GetDataString(TAG_CARD_ISSUER_NAME, issuerName);
		std::string footer1 ="",footer1common ="" ;
		//if(issuerName == "MASTERCARD"){
	//		footer1 = "I have chosen not to use the MasterCard currency conversion process and I will have no recourse against MasterCard concerning the currency conversion or its disclosure";
		//}else{
			footer1 = "I have been offered a choice of currencies including the merchant's local currency";
		//}
		footer1common = "My choice is final and transactions can also be conducted in ("+ totalAmt.GetSymbol()+")";
		if(issuerName == "MASTERCARD" || issuerName == "MAESTRO"){
			_view->SetDCC2(footer1,footer1common,"");
		}else{
			_view->SetDCC2(footer1,footer1common,"The Currency Conversion Service is provided to the merchant by FEXCO in association with CIB.");
		}
*/
	   std::string footer1 ="",footer1common ="" ;
	   footer1 = "I have been offered a choice of currencies including the merchant's local currency";
	   footer1common = "I acknowledge choice of currency and transactions can also be conducted in ("+ totalAmt.GetSymbol()+")";
	   _view->SetDCC2(footer1,footer1common,"Dynamic Currency Conversion (DCC) is offered by the merchant.");
	}
	long lTransInfo = 0;
	tagStat = m_pTxnDataCtr->GetDataLong(TAG_TXN_INFO, lTransInfo);
	if(tagStat == transaction::TAG_FOUND)
	{
		int txnStatus = common::DECLINED;
		m_pTxnDataCtr->GetDataInt(TAG_TXN_TRN_STATUS, txnStatus);

		int txnType;
		m_pTxnDataCtr->GetDataInt(TAG_TXN_TRN_TYPE, txnType);
		if(txnStatus == common::APPROVED)
		{
			if(((lTransInfo & TXN_INFO_CVM_SIGNATURE)) && _bIsMerchantCopy)
			{
				//_view->ShowSignLine();//use signcap line for capture signature and manual signature
				//ahmed

				bool printSignature = true;
				int cardEntryMode = 0;
				m_pTxnDataCtr->GetDataInt(TAG_CARD_ENTRY_MODE, cardEntryMode);
				if(cardEntryMode == card::ICard::CONTACT || cardEntryMode == card::ICard::CTLS){
					std::string strCVMRes;
					tagStat = m_pTxnDataCtr->GetDataString(TAG_CARD_9F34_CVM_RES, strCVMRes);
					if(tagStat == transaction::TAG_FOUND)
					{
						std::string strPrintVal = utility::bytes_to_hex((const unsigned char *)strCVMRes.c_str(), strCVMRes.length());
						std::bitset<8> binary(std::stoi(strPrintVal.substr(0,2),nullptr,16));
						std::string binaryString = binary.to_string();
						DBGF_TRACE("CVMResult:[%s][%s]", strPrintVal.c_str(),binaryString.c_str());
						std::string sig = binaryString.substr(2,6);
						if(sig != "011110")
							printSignature = false;
					}else{
						printSignature = false;
					}
				}
				if(printSignature){
				_view->ShowSignCapLine();
				}
			}else if(_bIsMerchantCopy){
				int cardEntryMode = 0;
				m_pTxnDataCtr->GetDataInt(TAG_CARD_ENTRY_MODE, cardEntryMode);

				int txntype = common::UNDEFINED;
				m_pTxnDataCtr->GetDataInt(TAG_TXN_TRN_TYPE, txntype);
				if( (cardEntryMode == card::ICard::MANUAL) &&  (txnType != common::VOID && txnType != common::REFUND ))
				{
					_view->ShowSignCapLine();
				}
				/*//--Mirna--290322-- Print Signature for CTLS when amount is below CVM limit
				else if ((cardEntryMode == card::ICard::CTLS) &&  (txnType != common::VOID && txnType != common::REFUND) && !(lTransInfo & TXN_INFO_CVM_ONLINE_PIN))
				{
					_view->ShowSignCapLine();
				}*/
			}

			/*if(lTransInfo & TXN_INFO_TIP_ADJUST_ALLOWED)
			{
				_view->ShowTipLine();
				_view->ShowTotalLine();
				_view->ShowTotal3(false);
			}*/
		}
	}
}
void FinancialTransactionReceipt::SetTransactionReceiptStatusTxt()
{
	 long txnInfo = 0L;
	 int lTrxStatus=common::DECLINED;
	 int lHostDec=HOST_DECLINED;
	 std::string respCode="";
	 m_pTxnDataCtr->GetDataInt(TAG_TXN_HOST_DECISION, lHostDec);
	 m_pTxnDataCtr->GetDataInt(TAG_TXN_TRN_STATUS,lTrxStatus);
	 m_pTxnDataCtr->GetDataLong(TAG_TXN_INFO, txnInfo);
	 m_pTxnDataCtr->GetDataString(TAG_TXN_HOST_RESPONSE_CODE, respCode);

	   std::string ReceiptStatusTXT;
	if(common::APPROVED==lTrxStatus)
	{
		ReceiptStatusTXT=tr(UI_STR_TRAN_APPROVED);
		if((txnInfo&TXN_INFO_COMPLETED_ONLINE)&&
		   (txnInfo&TXN_INFO_HOST_APPROVED)&&
		   (HOST_APPROVED==lHostDec))
		{
			 //ReceiptStatusTXT+= " "+tr(UI_STR_ONLINE);
		}
		else
		{
			//ReceiptStatusTXT+= " "+tr(UI_STR_OFFLINE);
		}
	   Translation::setLocale(1);
	   ReceiptStatusTXT+="\r\n";
	   ReceiptStatusTXT+="عملية مقبولة";
	   Translation::setLocale(0);
	}
	else
	{
		ReceiptStatusTXT=tr(UI_STR_TRAN_DECLINED);
		if((txnInfo&TXN_INFO_COMPLETED_ONLINE)&&
		   (txnInfo&TXN_INFO_HOST_DECLINED)&&
		   (HOST_DECLINED==lHostDec))
		{
			 //ReceiptStatusTXT+= " "+tr(UI_STR_ONLINE);
		}
		else
		{
			//ReceiptStatusTXT+= " "+tr(UI_STR_OFFLINE);
		}
	   Translation::setLocale(1);
	   ReceiptStatusTXT+="\r\n";
	   ReceiptStatusTXT+="عملية مرفوضة";
	   Translation::setLocale(0);
	}
   m_pTxnDataCtr->SetDataString(TAG_TXN_RECEIPT_STATUS_TEXT, ReceiptStatusTXT);
}
void FinancialTransactionReceipt::BuildTransactionResult()
{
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
	if(!statusAdditionalText.empty())
		_view->SetTransactionRes2(statusAdditionalText);

	long receiptInfo = 0;
	m_pTxnDataCtr->GetDataLong(TAG_TXN_RECEIPT_INFO, receiptInfo);

	if(_bIsMerchantCopy && (receiptInfo & TXN_INFO_ACTIVATE_MERCHANT_RISK_BANNER))
	{
		bool bInvBack = receiptInfo & TXN_INFO_OFFLINE_INDICATOR;

	    long txnInfo = 0;
	    m_pTxnDataCtr->GetDataLong(TAG_TXN_INFO, txnInfo);

		if(txnInfo & TXN_INFO_ABOVE_LIMIT)
		    _view->SetTransactionRes3(tr2(UI_STR_TXN_ABOVE_LIMIT), bInvBack);
		else
		    _view->SetTransactionRes3(tr2(UI_STR_TXN_BELOW_LIMIT), bInvBack);
	}
}

void FinancialTransactionReceipt::BuildFooter()
{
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
}

void FinancialTransactionReceipt::GetEntryModeStr(card::ICard::CardEntryMode nMode, std::string &str)
{
	switch(nMode)
	{
	case card::ICard::MANUAL:
	{
		int manualEntryType;
		m_pTxnDataCtr->GetDataInt(TAG_CARD_MANUAL_ENTRY_TYPE, manualEntryType);
		GetManualEntryTypeStr((card::ICard::_ManualEntryType)manualEntryType, str);
	}
		break;
	case card::ICard::MSR:
		str = tr2(UI_STR_CARD_EM_SWIPE);
		break;
	case card::ICard::CONTACT:
		str = tr2(UI_STR_CARD_EM_CONTACT);
		break;
	case card::ICard::CTLS:
		str = tr2(UI_STR_CARD_EM_CTLS);
		break;
	case card::ICard::POS_MSR:
		str = tr2(UI_STR_CARD_EM_POS_MSR);
		break;
	case card::ICard::POS_MANUAL:
		str = tr2(UI_STR_CARD_EM_POS_MANUAL);
		break;
	default:
		str = "";
	}
}

void FinancialTransactionReceipt::GetManualEntryTypeStr(card::ICard::_ManualEntryType nType, std::string &str)
{
	switch(nType)
	{
		case card::ICard::CUSTOMER:
			str = tr2(UI_STR_CARD_EM_MANUAL_CUSTOMER);
			break;
		case card::ICard::ECS:
			str = tr2(UI_STR_CARD_EM_MANUAL_ECS);
			break;
		case card::ICard::ECN:
			str = tr2(UI_STR_CARD_EM_MANUAL_ECN);
			break;
		case card::ICard::MAIL:
			str = tr2(UI_STR_CARD_EM_MANUAL_MAIL);
			break;
		case card::ICard::PHONE:
			str = tr2(UI_STR_CARD_EM_MANUAL_PHONE);
			break;
		case card::ICard::RCUR:
			str = tr2(UI_STR_CARD_EM_MANUAL_RCUR);
			break;
		case card::ICard::UNSPECIFY:
			str = tr2(UI_STR_CARD_EM_MANUAL_UNSPECIFY);
			break;
		default:
			str = tr2(UI_STR_CARD_EM_MANUAL);
			break;
	}
}

void FinancialTransactionReceipt::GetAccountTypeStr(common::AccountType accType, std::string &str)
{
	switch(accType)
	{
	case common::CREDIT:
	case common::DEFAULT:
		str = tr2(UI_STR_ACC_TYPE_CREDIT);
		break;
	case common::CHEQUE:
		str = tr2(UI_STR_ACC_TYPE_CHECK);
		break;
	case common::SAVINGS:
		str = tr2(UI_STR_ACC_TYPE_SAV);
		break;
	default:
		str = "";
	}
}

void FinancialTransactionReceipt::GetTotalLabelStr(common::TransactionType trType, common::TransactionType trParentType, std::string &str)
{
//	if(trType == common::VOID)
//		trType = trParentType;
//
//	switch(trType)
//	{
//        case common::PURCHASE:
//        case common::VOUCHER_ENTRY_PURCHASE:
//        case common::TIP_ADJUST:
//        case common::COMPLETION:
//            str = tr2(UI_STR_TOTAL_PURCHASE);
//            break;
//        case common::CASH_OUT:
//            str = tr2(UI_STR_TOTAL_CASH);
//            break;
//        case common::REFUND:
//        case common::VOUCHER_ENTRY_REFUND:
//            str = tr2(UI_STR_TOTAL_REFUND);
//            break;
//        case common::MERCHANT_DEPOSIT:
//            str = tr2(UI_STR_TOTAL_MRC_DEP);
//            break;
//        case common::PRE_AUTH:
//        case common::CANCELLATION:
//            str = tr2(UI_STR_TOTAL_PRE_AUTH);
//            break;
//        case common::CLEAR_REVERSAL:
//            str = tr2(UI_STR_TOTAL_CLEAR_REVERSAL);
//            break;
//        default:
            str = tr2(UI_STR_TOTAL_AMT);
//	}
}

bool FinancialTransactionReceipt::GetCardLabel(transaction::GenericDataContainer *pTxnDataCtr, std::string &strCardLabel)
{
    transaction::TagStatus tagStatus = transaction::TAG_NOTFOUND;

    strCardLabel.clear();
    tagStatus = pTxnDataCtr->GetDataString(TAG_CARD_APPL_NAME, strCardLabel);
    if((tagStatus == transaction::TAG_FOUND) && (strCardLabel.length() > 0))
        return true;

    tagStatus = pTxnDataCtr->GetDataString(TAG_CARD_84_DEDICATED_FILE_NAME, strCardLabel);
    if((tagStatus == transaction::TAG_FOUND) && (strCardLabel.length() > 0))
    {
        strCardLabel = utility::bytes_to_hex((const unsigned char*)strCardLabel.c_str(), strCardLabel.length());
        return true;
    }

    tagStatus = pTxnDataCtr->GetDataString(TAG_CARD_LABEL, strCardLabel);
    if((tagStatus == transaction::TAG_FOUND) && (strCardLabel.length() > 0))
        return true;

    return false;
}

bool FinancialTransactionReceipt::DisplayProgress()
{
    if(!m_pTxnDataCtr)
        return false;

    if(!_bDisplayProgress)
    	return true;

    std::string data;
    generic::StatusVC printingVC;
    if(_bDisableTxnResultDisplay)
    {
        printingVC.setStyle(generic::WAIT_STYLE);
    }
    else
    {
        int txnStatus = common::UNKNOWN;
        generic::IconType iconType = generic::CROSS_ICON;
        m_pTxnDataCtr->GetDataInt(TAG_TXN_TRN_STATUS, txnStatus);
        if (txnStatus == common::APPROVED)
            iconType = generic::CHECK_ICON;

        printingVC.setStyle(generic::ALERT_STYLE);
        printingVC.setIconType(iconType);

        data.clear();
    	m_pTxnDataCtr->GetDataString(TAG_TXN_DISPLAY_STATUS_TEXT, data);
    	printingVC.setHeader(data);
    }

    data.clear();
    m_pTxnDataCtr->GetDataString(TAG_TXN_TRN_NAME, data);
    printingVC.setTitle(data);
    printingVC.setMessage(tr(UI_STR_PRINTING_MESSAGE));
    printingVC.executeAsMessage();

    return true;
}

bool FinancialTransactionReceipt::IsReceiptPrinted()
{
    return m_printStatus;
}
