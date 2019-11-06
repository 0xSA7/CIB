/*
 * ReportReceipttReceipt.h
 *
 *  Created on: Nov 10, 2018
 *      Author: Hisham Zaher
 */

#ifndef SRC_FRAMEWORK_APPCOMPONENTS_FINANCIALTRANSACTIONS_REPORTRECEIPT_H_
#define SRC_FRAMEWORK_APPCOMPONENTS_FINANCIALTRANSACTIONS_REPORTRECEIPT_H_


#include <string>
#include "Framework\AppComponents\FinancialTransactions\FinancialTransactionReceipt.h"
#include "Framework\Core\Card\Card.h"
#include "Framework\Core\Card\CardTags.h"
#include "Framework\Core\Shared\Common.h"
#include "Framework\AppComponents\Config\IConfigProvider.h"//--HSHM--071117--
#include "Framework\AppComponents\Config\keys.h"//--HSHM--071117--
#include "Framework\AppComponents\AppComponents.h"
#include "Framework\AppComponents\Card\MerchantTags.h"
#include <sstream>
#include <iomanip>
class ReportReceipt : public FinancialTransactionReceipt
{
public:
	ReportReceipt(std::string aHTMLFile): FinancialTransactionReceipt(aHTMLFile){
		m_pIssuerTotals=NULL;
	};

	ReportReceipt(std::string aHTMLFile,transaction::GenericDataContainer *pTDC): FinancialTransactionReceipt(aHTMLFile){
		m_pIssuerTotals=NULL;

/*		config::IConfigProvider* mConfigProvider = AppComponents::getInstance()->getConfig();
		std::string strConfigParam ="";
		if ((mConfigProvider->get(config::CONFIG_MERCHANT_MERCHANT_NAME, strConfigParam)==true) && (strConfigParam != "NA"))
		{
			pTDC->SetDataString(TAG_MER_NAME,strConfigParam);
		}
		strConfigParam.clear();
		if ((mConfigProvider->get(config::CONFIG_MERCHANT_MERCHANT_ADDRESS, strConfigParam)==true) && (strConfigParam != "NA"))
		{
			pTDC->SetDataString(TAG_MER_ADDRESS,strConfigParam);

		}

		strConfigParam ="";
		if ((mConfigProvider->get(config::CONFIG_ACQUIRER_TERMINAL_ID, strConfigParam)==true) && (strConfigParam != "NA"))
		{
			pTDC->SetDataString(TAG_ACQ_M_TID,strConfigParam);
		}

		strConfigParam ="";
		if ((mConfigProvider->get(config::CONFIG_MERCHANT_ID, strConfigParam)==true) && (strConfigParam != "NA"))
		{
			pTDC->SetDataString(TAG_ACQ_M_MID,strConfigParam);
		}*/
	};
    virtual ~ReportReceipt(){};


    void SetIssuersTotals(std::vector<journal::VFIIssuerTotals> * aIssuerTotals){
    	m_pIssuerTotals=aIssuerTotals;
    };
protected:
    void BuildIssuersTotals(){
    	if(m_pIssuerTotals)
    	{
    		common::Amount amount;

    		for(std::vector<journal::VFIIssuerTotals>::iterator it = m_pIssuerTotals->begin(); it != m_pIssuerTotals->end(); it++)
    			{
    				DBGF_TRACE("Issuer label: %s", it->GetIssuerLabel().c_str());

    				DBGF_TRACE("Sale count: %d", it->GetSaleCount());
    				DBGF_TRACE("Sale DCC count: %d", it->GetSaleDCCCount());
    				DBGF_TRACE("Offline Sale count: %d", it->GetOfflineCount());
    				DBGF_TRACE("Offline Sale DCC count: %d", it->GetOfflineDCCCount());
    				DBGF_TRACE("Installment count: %d", it->GetInstallmentCount());
    				DBGF_TRACE("Tip count: %d", it->GetTipCount());
    				DBGF_TRACE("Refund count: %d", it->GetRefundCount());
    				DBGF_TRACE("Refund DCC count: %d", it->GetRefundDCCCount());
    				DBGF_TRACE("Cash count: %d", it->GetCashBackCount());
    				DBGF_TRACE("Surcharge count: %d", it->GetSurchargeCount());
    				DBGF_TRACE("Void Sale count: %d", it->GetVoidSaleCount());
    				DBGF_TRACE("Void Sale DCC count: %d", it->GetVoidSaleDCCCount());
    				DBGF_TRACE("Void Refund count: %d", it->GetVoidRefundCount());
    				DBGF_TRACE("Void Refund DCC count: %d", it->GetVoidRefundDCCCount());
    				DBGF_TRACE("Void Offline count: %d", it->GetVoidOfflineCount());
    				DBGF_TRACE("Void Offline DCC count: %d", it->GetVoidOfflineDCCCount());
    				DBGF_TRACE("Void Installment count: %d", it->GetVoidInstallmentCount());

    				amount = it->GetSaleAmount();
    				DBGF_TRACE("Sale amount: %s", amount.GetValue().c_str());

    				amount = it->GetSaleDCCAmount();
					DBGF_TRACE("Sale DCC amount: %s", amount.GetValue().c_str());

    				amount = it->GetOfflineAmount();
    				DBGF_TRACE("Offline Sale amount: %s", amount.GetValue().c_str());

    				amount = it->GetOfflineDCCAmount();
					DBGF_TRACE("Offline Sale DCC amount: %s", amount.GetValue().c_str());

    				amount = it->GetInstallmentAmount();
    				DBGF_TRACE("Installment amount: %s", amount.GetValue().c_str());


    				amount = it->GetTipAmount();
    				DBGF_TRACE("Tip amount: %s", amount.GetValue().c_str());

    				amount = it->GetRefundAmount();
    				DBGF_TRACE("Refund amount: %s", amount.GetValue().c_str());

    				amount = it->GetRefundDCCAmount();
					DBGF_TRACE("RefundDCC amount: %s", amount.GetValue().c_str());

    				amount = it->GetCashBackAmount();
    				DBGF_TRACE("Cash amount: %s", amount.GetValue().c_str());

    				amount = it->GetSurchargeAmount();
    				DBGF_TRACE("Surcharge amount: %s", amount.GetValue().c_str());

    				amount = it->GetVoidSaleAmount();
    				DBGF_TRACE("Void Sale amount: %s", amount.GetValue().c_str());

    				amount = it->GetVoidSaleDCCAmount();
					DBGF_TRACE("Void Sale DCC amount: %s", amount.GetValue().c_str());

    				amount = it->GetVoidRefundAmount();
    				DBGF_TRACE("Void Refund amount: %s", amount.GetValue().c_str());

    				amount = it->GetVoidRefundDCCAmount();
					DBGF_TRACE("Void Refund DCC amount: %s", amount.GetValue().c_str());

    				amount = it->GetVoidOfflineAmount();
    				DBGF_TRACE("Void Offline amount: %s", amount.GetValue().c_str());

    				amount = it->GetVoidOfflineDCCAmount();
					DBGF_TRACE("Void Offline DCC amount: %s", amount.GetValue().c_str());

    				amount = it->GetVoidInstallmentAmount();
    				DBGF_TRACE("Void Installment amount: %s", amount.GetValue().c_str());
    				_view->AddssuersTotals(*it);
    			}
    	}
    }
    void GetEntryModeStr(card::ICard::CardEntryMode nMode, std::string &str)
    {
    	switch(nMode)
    	{
    	case card::ICard::MANUAL:
    	{
    		int manualEntryType;

    		str ="Manual";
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
    void BuildTrxDetials(){
    	IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();
    	int TotalApprvoedTxns = 0;
    	TotalApprvoedTxns = acquirer->GetApprovedTransactionCount();
    	long txnInfo = 0;
    	int result =0;
    	transaction::GenericDataContainer approvedTxnData;//moved outside the loop
    	bool startfromFirst=true;

    	bool printHeaders = true;
    	std::vector<std::string> data;
    	while(TotalApprvoedTxns--)
    	{
			approvedTxnData.Reset();
			txnInfo = 0;
			bool adviceAvailable = false;
			if((result = acquirer->FetchApprovedTxn(approvedTxnData, adviceAvailable,startfromFirst)) != SUCCESS)
			return;

			startfromFirst=false;//
			if(!adviceAvailable)
			 return;

			//--HSHM--190418-- need to check if the trx is reversed ,voided or type void if yes skip
			approvedTxnData.GetDataLong(TAG_TXN_INFO, txnInfo);

			int txnType = common::UNDEFINED;
			approvedTxnData.GetDataInt(TAG_TXN_TRN_TYPE, txnType);

			if((txnInfo & TXN_INFO_REVERSAL)||(txnInfo & TXN_INFO_REPEAT_REVERSAL) || (txnInfo & TXN_INFO_VOIDED))
			   continue;
			if(txnType == common::PRE_AUTH)
				continue;

			if(printHeaders){
				data.push_back("RCPT#   TRANS   AUTH");
				data.push_back("ACCT NO/EXPIR DATE     CARD TYPE");
				data.push_back("VISA SPEC   TRACE");
				data.push_back("TRANS DATE   TRANS TIME");
				data.push_back("TOTAL");
				_view->AddTrxDetails(data);
				printHeaders = false;
			}
			data.clear();

			// RCPT# & TRACE
			long stan = 0;
			std::string Trace ="";
			approvedTxnData.GetDataLong(TAG_ACQ_M_STAN,stan);
			stringstream str;
			//str <<std::setw(6) << std::fill("0") <<std::right << stan ;
			str<< std::setw(6) << std::setfill('0') << std::right << stan;
			Trace = str.str();

			//TRANS
			std::string TrxName ="";
			approvedTxnData.GetDataString(TAG_TXN_TRN_NAME,TrxName);

			//AUTH
			std::string authCode="";
			approvedTxnData.GetDataString(TAG_ACQ_M_AUTH_CODE,authCode);



			//ACCT NO & EXP Date
			std::string cardNum= "",ExpDate ="";
			approvedTxnData.GetDataString(TAG_CARD_PAN,cardNum);
			cardNum.replace(6,6,"******");
			approvedTxnData.GetDataString(TAG_CARD_EXPIRY_DATE,ExpDate);
			ExpDate.replace(0,4,"****");

			//Card Type
			std::string issuerName ="";
			approvedTxnData.GetDataString(TAG_CARD_ISSUER_NAME, issuerName);

			//Visa SPec
			int nCardEntryMode = 0;
			std::string entryType ="";
			approvedTxnData.GetDataInt(TAG_CARD_ENTRY_MODE, nCardEntryMode);
			GetEntryModeStr((card::ICard::CardEntryMode)nCardEntryMode, entryType);

			//Date & Time
			tm dateTime = {0};
			approvedTxnData.GetDateTime(TAG_TXN_DATE_TIME, dateTime);
			std::string mdate="",mtime="";
			FormatDateTime(&dateTime,mdate,mtime);

			//Total
			common::Amount totalAmt;
			approvedTxnData.GetDataAmount(TAG_TXN_TOTAL_AMT,totalAmt);
			std::string amount = "";
			amount = totalAmt.GetFormattedValue(common::Amount::PREFIX_CURR_SYMBOL);
			int isDCC = 0;
			approvedTxnData.GetDataInt(TAG_TXN_IS_DCC,isDCC);
			if (isDCC ==1){
				common::Amount totalAmtDCC;
				std::string symbol="", decimal ="";
				approvedTxnData.GetDataString(TAG_TXN_DCC_CURR_SYMBOL,symbol);
				approvedTxnData.GetDataString(TAG_TXN_DCC_DECIMAL,decimal);

				approvedTxnData.GetDataAmount(TAG_TXN_TOTAL_DCC_AMT,totalAmtDCC);
				totalAmtDCC.SetSymbol(symbol);
				totalAmtDCC.SetExponent(std::stoi(decimal));
				amount = amount + "   " + totalAmtDCC.GetFormattedValue(common::Amount::PREFIX_CURR_SYMBOL);
			}
			data.push_back(Trace + "   " + TrxName +"   "+ authCode);
			data.push_back(cardNum + "/" + ExpDate +"   "+ issuerName);
			data.push_back(entryType + "   " + Trace);
			data.push_back(mdate + "   " + mtime);
			data.push_back(amount);

    	    _view->AddTrxDetails(data);
    	}
    }

	bool ConstructReport(){
			if(m_pTxnDataCtr == NULL)
				return false;

			if(!CreateNewReport())
				return false;

			if(!OnBeforeBuild())
				return false;

		//Generate report
			BuildHeader();

			BuildMerchantDetails();

			//always set the date & time field
			_view->SetDateTime(m_strDate, m_strTime);


			BuildTransactionType(m_strCurrentTransactionName);
			BuildBatchTime(m_batchOpenTime,m_batchLastTime);
			//All receipt/report names are in uppercase
			//utility::toUpper(m_strCurrentTransactionName);


			_view->SetTransactionType(m_strCurrentTransactionName);

			_view->SetBatchTime(m_batchOpenTime,m_batchLastTime);


			int type = 0;
			GetTransactionType(type);
			if(type == common::DETAILED_REPORT){
				BuildTrxDetials();
			}


			BuildIssuersTotals();

			BuildFooter();

			if(!OnAfterBuild())
				return false;

			return true;

	};
private:
	std::vector<journal::VFIIssuerTotals> * m_pIssuerTotals;
};




#endif /* SRC_FRAMEWORK_APPCOMPONENTS_FINANCIALTRANSACTIONS_REPORTRECEIPT_H_ */
