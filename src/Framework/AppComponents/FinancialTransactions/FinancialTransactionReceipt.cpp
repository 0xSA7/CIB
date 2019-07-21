/*
 * FinancialTransactionReceipt.cpp
 *
 *  Created on: June 11, 2014
 *      Author: Artak Galstyan
 */

#ifdef _VRXEVO
#include <svc_net.h>
#endif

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

FinancialTransactionReceipt::FinancialTransactionReceipt()
{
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
	
	_view = new PrinterView;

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

//////////////////////////////////////////////////////////////////////////
//VISA => SWIPE
	std::string strCardLabel;

	if(GetCardLabel(m_pTxnDataCtr, strCardLabel))
	{
        tagStat = m_pTxnDataCtr->GetDataInt(TAG_CARD_ENTRY_MODE, nCardEntryMode);
        if(tagStat == transaction::TAG_FOUND)
        {
            std::string strEntryMode;
            GetEntryModeStr((card::ICard::CardEntryMode)nCardEntryMode, strEntryMode);

            _view->AddTransactionItem(strCardLabel, strEntryMode);
        }
	}
//////////////////////////////////////////////////////////////////////////
//123456...123
	std::string strMaskedPan;
    if (GetMaskedCardNum(m_pTxnDataCtr, strMaskedPan))
    {
        std::string strExpiryDate;

        strExpiryDate.clear();
        GetMaskedExpiryDate(m_pTxnDataCtr, strExpiryDate);

        _view->AddTransactionItem(strMaskedPan, strExpiryDate);
    }

//////////////////////////////////////////////////////////////////////////
//ACCOUNT=>SAVINGS

	unsigned char cAcc = 0;
	tagStat = m_pTxnDataCtr->GetDataChar(TAG_TXN_ACCOUNT_TYPE, cAcc);
	if(tagStat == transaction::TAG_FOUND)
	{
		std::string strAccountType;
		GetAccountTypeStr((common::AccountType)cAcc, strAccountType);

		_view->AddTransactionItem(tr2(UI_STR_ACCOUNT), strAccountType);
	}

//////////////////////////////////////////////////////////////////////////
//APPROVAL CODE

	std::string strApprovalCode;
	tagStat = m_pTxnDataCtr->GetDataString(TAG_ACQ_M_AUTH_CODE, strApprovalCode);
	if(tagStat == transaction::TAG_FOUND)
	{
		if(!strApprovalCode.empty())
			_view->AddTransactionItem(tr2(UI_STR_AUTHID), strApprovalCode);
	}

//////////////////////////////////////////////////////////////////////////
//REFERENCE

	std::string strReference;
	tagStat = m_pTxnDataCtr->GetDataString(TAG_ACQ_M_RRN, strReference);
	if(tagStat == transaction::TAG_FOUND)
	{
		if(!strReference.empty())
			_view->AddTransactionItem(tr2(UI_STR_REFERENCE), strReference);
	}
//////////////////////////////////////////////////////////////////////////
//EMV data
	long txnInfo = 0L;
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

		std::string strAAC;
		tagStat = m_pTxnDataCtr->GetDataString(TAG_CARD_9F26_CRYPTOGRAM, strAAC);
		if(tagStat == transaction::TAG_FOUND)
		{
			strPrintVal = utility::bytes_to_hex((const unsigned char *)strAAC.c_str(), strAAC.length());

			std::string strKey;
			std::string strCID;
			tagStat = m_pTxnDataCtr->GetDataString(TAG_CARD_9F27_CID, strCID);
			if(tagStat == transaction::TAG_FOUND)
			{
				unsigned char CID = (unsigned char) strCID[0] & 0xC0; // Bit 8 and 7 indicates the result
				switch (CID)
				{
					case common::TC:
						strKey = tr2(UI_STR_TC);
						break;

					case common::ARQC:
						strKey = tr2(UI_STR_ARQC);
						break;

					case common::AAC:
						strKey = tr2(UI_STR_AAC);
						break;

					default:
						DBGF_TRACE("Invalid CID %d", CID);
						break;
				}
			}
			_view->AddEMVItem(strKey, strPrintVal);

		}
		

		int txnStatus = common::APPROVED;
		m_pTxnDataCtr->GetDataInt(TAG_TXN_TRN_STATUS, txnStatus);

		if(txnStatus == common::DECLINED)
		{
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
		}


	}


}

bool FinancialTransactionReceipt::GetMaskedCardNum(transaction::GenericDataContainer *pTxnDataCtr, std::string &strOut)
{
	transaction::TagStatus tagStat = transaction::TAG_NOTFOUND;

	std::string strCardNum;
	tagStat = pTxnDataCtr->GetDataString(TAG_CARD_PAN, strCardNum);
	if(tagStat != transaction::TAG_FOUND)
	{
		LOGF_ERROR("GetMaskedCardNum()::TAG_CARD_PAN not found");
		return false;
	}

	bool fullPAN = false;
	if((pTxnDataCtr->GetDataBool(TAG_TXN_FULL_PAN, fullPAN) == transaction::TAG_FOUND) && (fullPAN == true)) // Allow full PAN print
	{
	    strOut = strCardNum;
	    return true;
	}

	if(strCardNum.length() > 31 || strCardNum.length() < 3)
	{
		LOGF_ERROR("GetMaskedCardNum():: invalid cardnum length %d", strCardNum.length());
		return false;
	}

	std::string strMask;
	if(_bIsMerchantCopy)
	{
		tagStat = pTxnDataCtr->GetDataString(TAG_TXN_MASK_FORMAT_MERCH_COPY, strMask);
		if(tagStat != transaction::TAG_FOUND)
		{
			LOGF_ERROR("GetMaskedCardNum()::TAG_TXN_MASK_FORMAT_MERCH_COPY not found");
			return false;
		}
	}
	else
	{
		tagStat = pTxnDataCtr->GetDataString(TAG_TXN_MASK_FORMAT_CUST_COPY, strMask);
		if(tagStat != transaction::TAG_FOUND)
		{
			LOGF_ERROR("GetMaskedCardNum()::TAG_TXN_MASK_FORMAT_CUST_COPY not found");
			return false;
		}
	}

	if(strMask.length() < 2)
	{
		LOGF_ERROR("GetMaskedCardNum()::mask length is < 2 %s", strMask.c_str());
		return false;
	}

	int nNumberOfLeftDigits = strMask[0] - '0';
	int nNumberOfRightDigits = strMask[1] - '0';

	if(
		(nNumberOfLeftDigits < 0 || nNumberOfLeftDigits > 9) ||
		(nNumberOfRightDigits < 0 || nNumberOfRightDigits > 9)
		)
	{
		LOGF_ERROR("GetMaskedCardNum()::invalid mask %s", strMask.c_str());
		return false;
	}

	if(nNumberOfLeftDigits + nNumberOfRightDigits >= strCardNum.length() - 3)
	{
		LOGF_ERROR("GetMaskedCardNum()::invalid mask %s", strMask.c_str());
		return false;
	}

	strOut = "";
	for(int i = 0; i < nNumberOfLeftDigits; ++i)
	{
		strOut.push_back(strCardNum[i]);
	}
	strOut.append("...");

	for(int i = strCardNum.length() - nNumberOfRightDigits; i < strCardNum.length(); ++i)
	{
		strOut.push_back(strCardNum[i]);
	}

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

    bool maskExpiryDate = false;
    tagStat = pTxnDataCtr->GetDataBool(TAG_TXN_MASK_EXPIRY_DATE, maskExpiryDate);
    if((tagStat == transaction::TAG_FOUND) && maskExpiryDate)
    {
        strOut = "";
        return true;
    }

    DBGF_TRACE("Converting from YYMM to MMYY for the receipt only");
    // take month first as 2 digits started from position 2
    strOut.append(strExpirationDateYYMM, 2, 2);
    // put a stribe in between
    strOut.append("/");
    // take year as 2 digits started from 0
    strOut.append(strExpirationDateYYMM, 0, 2);

    return true;
}

void FinancialTransactionReceipt::BuildTransactionTotals()
{
	transaction::TagStatus tagStat = transaction::TAG_NOTFOUND;

	std::stringstream ss;

    common::Amount baseAmt;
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

    common::Amount totalAmt;
	tagStat = m_pTxnDataCtr->GetDataAmount(TAG_TXN_TOTAL_AMT, totalAmt);
	if(tagStat == transaction::TAG_FOUND)
	{
	    std::string totalMsg;
	    m_pTxnDataCtr->GetDataString(TAG_TXN_CURRENCY_NAME, totalMsg);
	    totalMsg  = tr2(UI_STR_TOTAL_CURR) + " " + totalMsg;
		_view->SetTotal3(totalMsg, totalAmt.GetFormattedValue(common::Amount::PREFIX_CURR_SYMBOL));
	}

	long lTransInfo = 0;
	tagStat = m_pTxnDataCtr->GetDataLong(TAG_TXN_INFO, lTransInfo);
	if(tagStat == transaction::TAG_FOUND)
	{
		int txnStatus = common::DECLINED;
		m_pTxnDataCtr->GetDataInt(TAG_TXN_TRN_STATUS, txnStatus);

		if(txnStatus == common::APPROVED)
		{
			if(lTransInfo & TXN_INFO_CVM_SIGNATURE && _bIsMerchantCopy)
			{
				_view->ShowSignLine();
			}

			if(lTransInfo & TXN_INFO_TIP_ADJUST_ALLOWED)
			{
				_view->ShowTipLine();
				_view->ShowTotalLine();
				_view->ShowTotal3(false);
			}
		}
	}
}

void FinancialTransactionReceipt::BuildTransactionResult()
{
	std::string statusText = "";
	std::string statusAdditionalText = "";

	m_pTxnDataCtr->GetDataString(TAG_TXN_RECEIPT_STATUS_TEXT, statusText);
	m_pTxnDataCtr->GetDataString(TAG_TXN_RECEIPT_ADDITIONAL_STATUS_TEXT, statusAdditionalText);

	if(!statusText.empty())
	_view->SetTransactionRes1(statusText);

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
	if(trType == common::VOID)
		trType = trParentType;

	switch(trType)
	{
        case common::PURCHASE:
        case common::VOUCHER_ENTRY_PURCHASE:
        case common::TIP_ADJUST:
        case common::COMPLETION:
            str = tr2(UI_STR_TOTAL_PURCHASE);
            break;
        case common::CASH_OUT:
            str = tr2(UI_STR_TOTAL_CASH);
            break;
        case common::REFUND:
        case common::VOUCHER_ENTRY_REFUND:
            str = tr2(UI_STR_TOTAL_REFUND);
            break;
        case common::MERCHANT_DEPOSIT:
            str = tr2(UI_STR_TOTAL_MRC_DEP);
            break;
        case common::PRE_AUTH:
        case common::CANCELLATION:
            str = tr2(UI_STR_TOTAL_PRE_AUTH);
            break;
        case common::CLEAR_REVERSAL:
            str = tr2(UI_STR_TOTAL_CLEAR_REVERSAL);
            break;
        default:
            str = tr2(UI_STR_TOTAL_AMT);
	}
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
