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
#include "Framework\AppComponents\Acquirer\UPG_Tags.h"
#include "Framework\AppComponents\Acquirer\IPN_Tags.h"
#include "Framework\AppComponents\Journal\UPGJournal.h"
#include "version.h"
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
				//MPGS RCPT NO
				std::string DefTrx="";
				AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_TERMINAL_DEFTRX), DefTrx);
				if(DefTrx =="2")
				{
				data.push_back("MPGS RECPT NO");
				}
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

			//MPGS RCPT NO
			std::string DefTrx="";
			AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_TERMINAL_DEFTRX), DefTrx);
			std::string MPGSRCPTNO="";

			if(DefTrx =="2")
			{
				approvedTxnData.GetDataString(TAG_ACQ_MPGS_RCPTNO,MPGSRCPTNO);
			}

			//ACCT NO & EXP Date
			std::string strMask="";
			AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_TERMINAL_BATCH_MASK), strMask);
			if(strMask =="")
				strMask="351";
			std::string cardNum= "",ExpDate ="";
			approvedTxnData.GetDataString(TAG_CARD_PAN,cardNum);
			approvedTxnData.GetDataString(TAG_CARD_EXPIRY_DATE,ExpDate);

			for(int i = (strMask[0]- '0'); i < cardNum.length()-(strMask[1]- '0'); ++i)
			{
				cardNum[i] ='*';
			}

		    if(strMask[2]=='1')
		    {
		    	ExpDate = "**/**";
		    }
		    else
		    {
		    	std::string strOut="";
				// take month first as 2 digits started from position 2
				strOut.append(ExpDate, 2, 2);
				// put a stribe in between
				strOut.append("/");
				// take year as 2 digits started from 0
				strOut.append(ExpDate, 0, 2);
				ExpDate=strOut;
		    }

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
			if(DefTrx =="2")
				{
					data.push_back(MPGSRCPTNO);
				}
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
			_view->SetSoftwareVersion(SOFTWARE_VERSION);

			BuildTransactionType(m_strCurrentTransactionName);
			BuildBatchTime(m_batchOpenTime,m_batchLastTime);
			//All receipt/report names are in uppercase
			//utility::toUpper(m_strCurrentTransactionName);


			_view->SetTransactionType(m_strCurrentTransactionName);

			_view->SetBatchTime(m_batchOpenTime,m_batchLastTime);
			std::string DefTrx="";
		AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_TERMINAL_DEFTRX), DefTrx);
		if (DefTrx == "2") {
			std::string MpgsBatchNo = "";
			AppComponents::getInstance()->getConfig()->get(
					config::CONFIG_HOST_MERCHANT_CONFIG_MPGS_BATCH_NO,
					MpgsBatchNo);
			if (!MpgsBatchNo.empty())
				_view->SetMPGSBatchNo(MpgsBatchNo);
		}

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


class UPGReportReceipt : public FinancialTransactionReceipt
{
public:
	UPGReportReceipt(std::string aHTMLFile): FinancialTransactionReceipt(aHTMLFile){
		m_pBatchTotals=NULL;
	};

	UPGReportReceipt(std::string aHTMLFile,transaction::GenericDataContainer *pTDC): FinancialTransactionReceipt(aHTMLFile){
		m_pBatchTotals=NULL;
	};
    virtual ~UPGReportReceipt(){};


    void SetUPGTotals(journal::UPGBatchTotals* aIssuerTotals){
    	m_pBatchTotals=aIssuerTotals;
    };
protected:
    void UpdateFields()
{
	if(m_pTxnDataCtr)
	{
		transaction::TagStatus tagStat = transaction::TAG_NOTFOUND;

        // Receipt Header
        std::string header;
      //  m_pTxnDataCtr->GetDataString(TAG_TXN_RECEIPT_HEADER, header);
      //  utility::replaceStringInPlace(header, "/", "\n");
       // _merchantPrintInfo._strName = header;

        //Merchant name and address
		std::string MerchName="";
		std::string MerchNameOnly="";
		std::string MerchAddress="";
		std::string MerchCity ="";
		std::string MerchCountry ="";
		AppComponents::getInstance()->getConfig()->get(config::CONFIG_MERCHANT_MERCHANT_NAME, MerchName);
		_merchantPrintInfo._strMerchNameOnly = MerchName;
		AppComponents::getInstance()->getConfig()->get(config::CONFIG_MERCHANT_MERCHANT_ADDRESS, MerchAddress);
		AppComponents::getInstance()->getConfig()->get(config::CONFIG_MERCHANT_CITY, MerchCity);
		AppComponents::getInstance()->getConfig()->get(config::CONFIG_MERCHANT_COUNTRY_AMEX, MerchCountry);
		MerchCity = MerchCity + " " + MerchCountry;
		MerchName+="\n"+MerchAddress+"\n"+MerchCity;

		_merchantPrintInfo._strName = MerchName;

        //get terminal id
		m_pTxnDataCtr->GetDataString(TAG_ACQ_M_TID, _merchantPrintInfo._strTID);

		//merchant id
		m_pTxnDataCtr->GetDataString(TAG_ACQ_M_MID, _merchantPrintInfo._strMID);


		m_pTxnDataCtr->GetDataString(TAG_UPG_TerminalId, _merchantPrintInfo._str_QR_TID);

		m_pTxnDataCtr->GetDataString(TAG_UPG_MerchantId, _merchantPrintInfo._str_QR_MID);

		//Merchant name and address
	/*	std::string MerchName;
		tagStat = m_pTxnDataCtr->GetDataString(TAG_MER_NAME, MerchName);
		if(tagStat == transaction::TAG_FOUND)
		{

			std::string MerchAddress;
			if( m_pTxnDataCtr->GetDataString(TAG_MER_ADDRESS, MerchAddress) == transaction::TAG_FOUND)
			{
				MerchName+="\n"+MerchAddress;
			}
			_merchantPrintInfo._strName = MerchName;
		}*/

		//Transaction time
		tm dateTime = {0};
		m_pTxnDataCtr->GetDateTime(TAG_TXN_DATE_TIME, dateTime);
		FormatDateTime(&dateTime);


//////////////////////////////////////////////////////////////////////////
	}
}
	void BuildUPGTotals(){
	    	if(m_pBatchTotals)
	    	{
	    		common::Amount amount;
	    		DBGF_TRACE("Sale count: %d", m_pBatchTotals->GetSaleCount());
	    		DBGF_TRACE("Refund count: %d", m_pBatchTotals->GetRefundCount());

	    		amount = m_pBatchTotals->GetSaleAmount();
	    		DBGF_TRACE("Sale amount: %s", amount.GetValue().c_str());

	    		amount = m_pBatchTotals->GetRefundAmount();
	    		DBGF_TRACE("Refund amount: %s", amount.GetValue().c_str());
         		_view->AddUPGTotals(*m_pBatchTotals);
	    	}
	    }
	virtual bool ConstructReport(){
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
				_view->SetSoftwareVersion(SOFTWARE_VERSION);
				BuildTransactionType(m_strCurrentTransactionName);
				BuildBatchTime(m_batchOpenTime,m_batchLastTime);
				//All receipt/report names are in uppercase
				//utility::toUpper(m_strCurrentTransactionName);

				_view->SetTransactionType(m_strCurrentTransactionName);
				//_view->SetBatchTime(m_batchOpenTime,m_batchLastTime);
				_view->SetBatchName("QR Batch");

				BuildTrxDetials();


				BuildUPGTotals();

				BuildFooter();

				if(!OnAfterBuild())
					return false;

				return true;

		};
	 virtual void BuildTrxDetials(){
	    	IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();
	    	int TotalApprvoedTxns = 0;
	    	TotalApprvoedTxns = GetApprovedTransactionCount();
	    	long txnInfo = 0;
	    	int result =0;
	    	transaction::GenericDataContainer approvedTxnData;//moved outside the loop
	    	bool startfromFirst=true;

	    	std::string lData;
	    	while(TotalApprvoedTxns--)
	    	{
				approvedTxnData.Reset();
				txnInfo = 0;
				bool adviceAvailable = false;
				if((result = FetchApprovedTxn(approvedTxnData, adviceAvailable,startfromFirst)) != SUCCESS)
				return;

				startfromFirst=false;//
				if(!adviceAvailable)
				 return;

				//--HSHM--190418-- need to check if the trx is reversed ,voided or type void if yes skip
				approvedTxnData.GetDataLong(TAG_TXN_INFO, txnInfo);

				int txnType = common::UNDEFINED;
				approvedTxnData.GetDataInt(TAG_TXN_TRN_TYPE, txnType);

				if((txnInfo & TXN_INFO_REVERSAL)||(txnInfo & TXN_INFO_REPEAT_REVERSAL))
				   continue;

				std::string payerNum="",paiedthrough="",trxDateTime="",TrxName="",amount="",l_UPG_QR_TXN_SystemReference="",l_UPG_SystemReference="",l_UPG_PayerName="",l_TrxID="";


				TrxName.clear();
				if(txnType!= common::UPG_REFUND){   //changing the names instead of  meeza ..//--EMAD--171220--
					approvedTxnData.SetDataString(TAG_TXN_TRN_NAME,"QR Sale TRX");

				}
				else
				{
					approvedTxnData.SetDataString(TAG_TXN_TRN_NAME,"QR Refund TRX");
				}
				approvedTxnData.GetDataString(TAG_TXN_TRN_NAME,TrxName);

				approvedTxnData.GetDataString(TAG_UPG_Payer,payerNum);

				paiedthrough.clear();
				approvedTxnData.GetDataString(TAG_UPG_PaidThrough,paiedthrough);

				amount.clear();
				approvedTxnData.GetDataString(TAG_UPG_AmountTrxn,lData);
				if(lData.length()>0)
				{
					common::Amount totalAmt;
					totalAmt.SetValue(lData);
					amount=totalAmt.GetFormattedValue(common::Amount::PREFIX_CURR_SYMBOL);


				}

				std::string lStr_dateTime;
				approvedTxnData.GetDataString(TAG_UPG_DateTimeLocalTrxn, lStr_dateTime);
				tm ltm;

				char szTimeBuff[64];
				lData.clear();
				memset(szTimeBuff,0,sizeof(szTimeBuff));

				if(lStr_dateTime.length()==12){
				int IData_year,IData_mon,IData_day,IData_hour,IData_min,IData_sec=0;
				std::sscanf(lStr_dateTime.c_str(),"%2d%2d%2d%2d%2d%2d",&IData_year,&IData_mon,&IData_day,&IData_hour,&IData_min,&IData_sec);



				ltm.tm_year=(IData_year+2000)-1900;
				ltm.tm_mon=IData_mon-1;
				ltm.tm_mday=IData_day;
				ltm.tm_hour=IData_hour;
				ltm.tm_min=IData_min;
				ltm.tm_sec=IData_sec;
				char szTimeBuff[64];
				lData.clear();
				memset(szTimeBuff,0,sizeof(szTimeBuff));
				strftime(szTimeBuff, 64, "%d/%m/%Y", &ltm);
				lData = szTimeBuff;
				trxDateTime=lData;
				}

				lData.clear();
				memset(szTimeBuff,0,sizeof(szTimeBuff));
				strftime(szTimeBuff, 64, "%H:%M:%S", &ltm);
				lData = szTimeBuff;

				trxDateTime+=" "+lData;



				int lTrxID;
				approvedTxnData.GetDataInt(TAG_TXN_TRN_TYPE,lTrxID);


	    		if(lTrxID!= common::UPG_REFUND){
	    			approvedTxnData.GetDataString(TAG_UPG_QR_TXN_SysRef_ToRefund,l_UPG_QR_TXN_SystemReference);

	    			        		//approvedTxnData.GetDataString(TAG_UPG_SystemReference,l_UPG_SystemReference); // commented as not needed //--EMAD--171220--

	    						//approvedTxnData.GetDataString(TAG_UPG_PayerName,l_UPG_PayerName);// commented as not needed //--EMAD--171220--

	    		}
	    		else
	    		{
	        		approvedTxnData.GetDataString(TAG_UPG_SystemReference,l_UPG_QR_TXN_SystemReference);
	    		}

				approvedTxnData.GetDataString(TAG_UPG_NetworkReference,l_TrxID);
				 ///////////////////////////////////////////////////////////////////////////

				 	 if(l_TrxID.length())
				 	 {
				 		 std::string lTrxID;
				 		if((l_TrxID.length()-1)>l_TrxID.find_last_of("-"))
				 		    lTrxID=l_TrxID.substr(l_TrxID.find_last_of("-")+1);
				 		else
				 			lTrxID=l_TrxID;
				 		l_TrxID=lTrxID;
				 	 }

	    		 _view->AddUPGTrxDetails( payerNum,paiedthrough,trxDateTime,TrxName,amount,l_UPG_QR_TXN_SystemReference,l_UPG_SystemReference,l_UPG_PayerName,l_TrxID,lTrxID);

	    	}
	    }
	private:
    int GetApprovedTransactionCount(){
    int totalTxnCount = 0;
    	transaction::GenericDataContainer TxnDataContainer;

    	journal::IJournal* ljournal = AppComponents::getInstance()->getUPGJournal();
    	if (ljournal == NULL) {
    		DBGF_TRACE("jounral is not defined");
    		return 0;
    	}

    	if (ljournal->GetTxnCount(TXN_INFO_HOST_APPROVED|TXN_INFO_COMPLETED_OFFLINE, totalTxnCount,
    			TxnDataContainer) != SUCCESS) //--HSHM--190418-- should take reversal of approved transactions as well //added completed offline to take offline transactions in consideration note if advice was approved both TXN_INFO_HOST_APPROVED and TXN_INFO_COMPLETED_OFFLINE are set
    		return 0;

    	return totalTxnCount;
    }
    int FetchApprovedTxn(
    		transaction::GenericDataContainer& /*[in,out]*/AdviceTxnData,
    		bool &adviceAvailable, bool aFromStart) {
    	int result = -1, totalCount = 0;

    	adviceAvailable = false;

    	journal::IJournal* journal = AppComponents::getInstance()->getUPGJournal();
    	static journal::Position pos = journal::First_Record; //--HSHM--220418 why???
    	if (aFromStart) {
    		pos = journal::First_Record;
    	}

    	if (pos == journal::First_Record) {
    		result = journal->Query(TXN_INFO_HOST_APPROVED|TXN_INFO_COMPLETED_OFFLINE, AdviceTxnData,
    				totalCount, pos);//--HSHM--190418-- should take reversal of approved transactions as well //added completed offline to take offline transactions in consideration note if advice was approved both TXN_INFO_HOST_APPROVED and TXN_INFO_COMPLETED_OFFLINE are set

    		pos = journal::Next_Record;
    	} else {
    		result = journal->Query(TXN_INFO_HOST_APPROVED|TXN_INFO_COMPLETED_OFFLINE, AdviceTxnData,
    				totalCount, pos);//--HSHM--190418-- should take reversal of approved transactions as well //added completed offline to take offline transactions in consideration note if advice was approved both TXN_INFO_HOST_APPROVED and TXN_INFO_COMPLETED_OFFLINE are set

    	}
    	if (result != SUCCESS) {
    		if ((result == JOURNAL_NO_MATCHING_RECORD_FOUND)/* || (result == BENDIGO_JOURNAL_BATCH_EMPTY_ERROR)*/) {
    			ClearException();
    			return SUCCESS;
    		}

    		ERROR_RETURN(result);
    	}

    	adviceAvailable = true;
    	return SUCCESS;
    }

private:
	journal::UPGBatchTotals * m_pBatchTotals;
};

/////////////////////////////////////////////////////////////////////
class UPGFilterReceipt : public FinancialTransactionReceipt
{
public:
	UPGFilterReceipt(std::string aHTMLFile): FinancialTransactionReceipt(aHTMLFile){
		m_pFilterTransactions=NULL;
	};

	UPGFilterReceipt(std::string aHTMLFile,transaction::GenericDataContainer *pTDC): FinancialTransactionReceipt(aHTMLFile){
		m_pFilterTransactions=NULL;


	};
    virtual ~UPGFilterReceipt(){};


    void SetUPGFilterTransactions(vfiipc::JSObject* aIssuerTotals){
    	m_pFilterTransactions=aIssuerTotals;
    };
protected:
    void UpdateFields()
{
	if(m_pTxnDataCtr)
	{
		transaction::TagStatus tagStat = transaction::TAG_NOTFOUND;

        // Receipt Header
        std::string header;
      //  m_pTxnDataCtr->GetDataString(TAG_TXN_RECEIPT_HEADER, header);
      //  utility::replaceStringInPlace(header, "/", "\n");
       // _merchantPrintInfo._strName = header;

        //Merchant name and address
		std::string MerchName="";
		std::string MerchNameOnly="";
		std::string MerchAddress="";
		std::string MerchCity ="";
		std::string MerchCountry ="";
		AppComponents::getInstance()->getConfig()->get(config::CONFIG_MERCHANT_MERCHANT_NAME, MerchName);
		_merchantPrintInfo._strMerchNameOnly = MerchName;
		AppComponents::getInstance()->getConfig()->get(config::CONFIG_MERCHANT_MERCHANT_ADDRESS, MerchAddress);
		AppComponents::getInstance()->getConfig()->get(config::CONFIG_MERCHANT_CITY, MerchCity);
		AppComponents::getInstance()->getConfig()->get(config::CONFIG_MERCHANT_COUNTRY_AMEX, MerchCountry);
		MerchCity = MerchCity + " " + MerchCountry;
		MerchName+="\n"+MerchAddress+"\n"+MerchCity;

		_merchantPrintInfo._strName = MerchName;

        //get terminal id
		m_pTxnDataCtr->GetDataString(TAG_ACQ_M_TID, _merchantPrintInfo._strTID);

		//merchant id
		m_pTxnDataCtr->GetDataString(TAG_ACQ_M_MID, _merchantPrintInfo._strMID);


		m_pTxnDataCtr->GetDataString(TAG_UPG_TerminalId, _merchantPrintInfo._str_QR_TID);

		m_pTxnDataCtr->GetDataString(TAG_UPG_MerchantId, _merchantPrintInfo._str_QR_MID);

		//Merchant name and address
	/*	std::string MerchName;
		tagStat = m_pTxnDataCtr->GetDataString(TAG_MER_NAME, MerchName);
		if(tagStat == transaction::TAG_FOUND)
		{

			std::string MerchAddress;
			if( m_pTxnDataCtr->GetDataString(TAG_MER_ADDRESS, MerchAddress) == transaction::TAG_FOUND)
			{
				MerchName+="\n"+MerchAddress;
			}
			_merchantPrintInfo._strName = MerchName;
		}*/

		//Transaction time
		tm dateTime = {0};
		m_pTxnDataCtr->GetDateTime(TAG_TXN_DATE_TIME, dateTime);
		FormatDateTime(&dateTime);


//////////////////////////////////////////////////////////////////////////
	}
}
	void BuildUPGTotals(){

	    		common::Amount amount;
	    		DBGF_TRACE("Sale count: %d", m_pBatchTotals.GetSaleCount());
	    		DBGF_TRACE("Refund count: %d", m_pBatchTotals.GetRefundCount());

	    		amount = m_pBatchTotals.GetSaleAmount();
	    		DBGF_TRACE("Sale amount: %s", amount.GetValue().c_str());

	    		amount = m_pBatchTotals.GetRefundAmount();
	    		DBGF_TRACE("Refund amount: %s", amount.GetValue().c_str());
         		_view->AddUPGTotals(m_pBatchTotals);

	    }
	virtual bool ConstructReport(){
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

				m_batchOpenTime=((*m_pFilterTransactions)(QR_FIELDS_STR[QR_Date])).getString();
				//BuildBatchTime(m_batchOpenTime,m_batchLastTime);
				//All receipt/report names are in uppercase
				//utility::toUpper(m_strCurrentTransactionName);

				//_view->SetTransactionType(m_strCurrentTransactionName);
				//_view->SetBatchTime(m_batchOpenTime,m_batchLastTime);
				//_view->SetBatchName("QR Batch");

				BuildTrxDetials();


				BuildUPGTotals();

				BuildFooter();

				if(!OnAfterBuild())
					return false;

				return true;

		};
    virtual void BuildTrxDetials(){
    	IAcquirer* acquirer = AppComponents::getInstance()->getAcquirer();

    	long txnInfo = 0;
    	int result =0;
    	bool startfromFirst=true;
    	vfiipc::JSObject lDateTransactions=(*m_pFilterTransactions)(QR_FIELDS_STR[QR_DateTransactions]);
    	std::string lData;
    	for(int i=0;i<lDateTransactions.size();i++)
    	{
    		vfiipc::JSObject lDayTransactionData;
    		if(lDayTransactionData.load(lDateTransactions[i]))
    		{

    		  	UPGFilterTrxDetails lUPGFilterTrxDetails;
			//std::string payerNum="",paiedthrough="",trxDateTime="",TrxName="",amount="",l_UPG_QR_TXN_SystemReference="",l_UPG_SystemReference="",l_UPG_PayerName="",l_TrxID="";


			//TrxName.clear();
    			//lUPGFilterTrxDetails._TrxName=lDayTransactionData(QR_FIELDS_STR[QR_TransType]).getString();

    			lUPGFilterTrxDetails._PayerNum=lDayTransactionData(QR_FIELDS_STR[QR_MobileNumber]).getString();


    			lUPGFilterTrxDetails._Paidthrough=lDayTransactionData(QR_FIELDS_STR[QR_TransactionChannel]).getString();

			//amount.clear();
			lData=lDayTransactionData(QR_FIELDS_STR[QR_AmountTrxn]).getString();
			common::Amount totalAmt;

			if(lData.length()>0)
			{

				totalAmt.SetValue(lData);
				lUPGFilterTrxDetails._Amount=totalAmt.GetFormattedValue(common::Amount::PREFIX_CURR_SYMBOL);


			}

			lUPGFilterTrxDetails._TrxDateTime=lDayTransactionData(QR_FIELDS_STR[QR_TxnDateTime]).getString();




			bool lTrxIsRefund=lDayTransactionData(QR_FIELDS_STR[QR_IsRefund]).getBool();

    		if(!lTrxIsRefund){

    			lUPGFilterTrxDetails._TrxName="QR Sale TRX";
    			lUPGFilterTrxDetails._UPG_SystemReference=lDayTransactionData(QR_FIELDS_STR[QR_TransactionId]).getString();
    			lUPGFilterTrxDetails._UPG_PayerName=lDayTransactionData(QR_FIELDS_STR[QR_PayerName]).getString();
        		m_pBatchTotals.SetSaleCount(m_pBatchTotals.GetSaleCount()+1);
        		m_pBatchTotals.SetSaleAmount(m_pBatchTotals.GetSaleAmount()+totalAmt);
    		}
    		else
    		{
    			lUPGFilterTrxDetails._TrxName="QR Refund TRX";
    			lUPGFilterTrxDetails._UPG_QR_TXN_SystemReference=lDayTransactionData(QR_FIELDS_STR[QR_TransactionId]).getString();
        		m_pBatchTotals.SetRefundCount(m_pBatchTotals.GetRefundCount()+1);
        		m_pBatchTotals.SetRefundAmount(m_pBatchTotals.GetRefundAmount()+totalAmt);
        		//add original transaction id for refund
    			lUPGFilterTrxDetails._UPG_Original_SystemReference=lDayTransactionData(QR_FIELDS_STR[QR_OriginalTxnId]).getString();
    		}

			std::string l_TrxID=lDayTransactionData(QR_FIELDS_STR[QR_ExternalTxnId]).getString();
			if("null"==l_TrxID)
			{
				l_TrxID.clear();
			}
			 ///////////////////////////////////////////////////////////////////////////

			 	 if(l_TrxID.length())
			 	 {
			 		 std::string lTrxID;
			 		if((l_TrxID.length()-1)>l_TrxID.find_last_of("-"))
			 		    lTrxID=l_TrxID.substr(l_TrxID.find_last_of("-")+1);
			 		else
			 			lTrxID=l_TrxID;
			 		l_TrxID=lTrxID;
			 	 }
			 	lUPGFilterTrxDetails._TrxId=l_TrxID;
    		 _view->AddUPGFilterTrxDetails(lUPGFilterTrxDetails);
    		}
    	}
    }

private:
    vfiipc::JSObject * m_pFilterTransactions;
    journal::UPGBatchTotals m_pBatchTotals;
};


//IPN
class IPNReportReceipt : public FinancialTransactionReceipt
{
public:
	IPNReportReceipt(std::string aHTMLFile): FinancialTransactionReceipt(aHTMLFile){
		m_pBatchTotals=NULL;

	};

	IPNReportReceipt(std::string aHTMLFile,transaction::GenericDataContainer *pTDC): FinancialTransactionReceipt(aHTMLFile){
		m_pBatchTotals=NULL;

	};
    virtual ~IPNReportReceipt(){};


    void SetIPNTotals(journal::IPNBatchTotals* aIssuerTotals){
    	m_pBatchTotals=aIssuerTotals;
    };

protected:
    void UpdateFields()
{
	if(m_pTxnDataCtr)
	{
		transaction::TagStatus tagStat = transaction::TAG_NOTFOUND;

        //Merchant name and address
		std::string MerchName="";
		std::string MerchNameOnly="";
		std::string MerchAddress="";
		std::string MerchCity ="";
		std::string MerchCountry ="";
		AppComponents::getInstance()->getConfig()->get(config::CONFIG_MERCHANT_MERCHANT_NAME, MerchName);
		_merchantPrintInfo._strMerchNameOnly = MerchName;
		AppComponents::getInstance()->getConfig()->get(config::CONFIG_MERCHANT_MERCHANT_ADDRESS, MerchAddress);
		AppComponents::getInstance()->getConfig()->get(config::CONFIG_MERCHANT_CITY, MerchCity);
		AppComponents::getInstance()->getConfig()->get(config::CONFIG_MERCHANT_COUNTRY_AMEX, MerchCountry);
		MerchCity = MerchCity + " " + MerchCountry;
		MerchName+="\n"+MerchAddress+"\n"+MerchCity;

		_merchantPrintInfo._strName = MerchName;

       //get terminal id
	   m_pTxnDataCtr->GetDataString(TAG_ACQ_M_TID, _merchantPrintInfo._strTID);

        //get IPN TID
		m_pTxnDataCtr->GetDataString(TAG_IPN_terminal_id, _merchantPrintInfo._str_QR_TID);

		//IPN MID
		m_pTxnDataCtr->GetDataString(TAG_IPN_merchant_id, _merchantPrintInfo._str_QR_MID);

		//Transaction time
		tm dateTime = {0};
		m_pTxnDataCtr->GetDateTime(TAG_TXN_DATE_TIME, dateTime);
		FormatDateTime(&dateTime);

	}
}
	void BuildIPNTotals(){
	    	if(m_pBatchTotals)
	    	{
	    		common::Amount amount;
	    		DBGF_TRACE("Sale count: %d", m_pBatchTotals->GetSaleCount());
	    		DBGF_TRACE("Refund count: %d", m_pBatchTotals->GetRefundCount());

	    		amount = m_pBatchTotals->GetSaleAmount();
	    		DBGF_TRACE("Sale amount: %s", amount.GetValue().c_str());

	    		amount = m_pBatchTotals->GetRefundAmount();
	    		DBGF_TRACE("Refund amount: %s", amount.GetValue().c_str());
         		_view->AddIPNTotals(*m_pBatchTotals);
	    	}
	    }
	virtual bool ConstructReport(){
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

				_view->SetTransactionType(m_strCurrentTransactionName);

				int type = 0;
				GetTransactionType(type);

				BuildTrxDetials();

				BuildIPNTotals();

				BuildFooter();

				if(!OnAfterBuild())
					return false;

				return true;

		};
    virtual void BuildTrxDetials(){
    	IAcquirer* acquirer = AppComponents::getInstance()->getAcquirer();
    	int TotalApprvoedTxns = 0;
    	TotalApprvoedTxns = GetApprovedTransactionCount();
    	long txnInfo = 0;
    	int result =0;
    	transaction::GenericDataContainer approvedTxnData;//moved outside the loop
    	bool startfromFirst=true;
    	journal::Position pos = journal::Position::First_Record;

    	std::string lData;
    	while(TotalApprvoedTxns--)
    	{
			approvedTxnData.Reset();
			txnInfo = 0;
			bool adviceAvailable = false;
			if((result = FetchApprovedTxn(approvedTxnData, adviceAvailable,pos)) != SUCCESS)
				return;

			if(!adviceAvailable)
			 return;

			pos = journal::Position::Next_Record;
			//--HSHM--190418-- need to check if the trx is reversed ,voided or type void if yes skip
			approvedTxnData.GetDataLong(TAG_TXN_INFO, txnInfo);

			int txnType = common::UNDEFINED;
			int txnStatus = common::UNKNOWN;

			approvedTxnData.GetDataInt(TAG_TXN_TRN_TYPE, txnType);
			approvedTxnData.GetDataInt(TAG_TXN_TRN_STATUS, txnStatus);

			// #715--Mostafa--060525 "View in the Report Approved Transactions ONLY"
			if((txnInfo & TXN_INFO_REVERSAL)||(txnInfo & TXN_INFO_REPEAT_REVERSAL)||(txnStatus!=common::APPROVED))
			   continue;

			IpnTxnDetails ipnTxnDetails{};

			int txntype = 0;
			approvedTxnData.GetDataInt(TAG_TXN_TRN_TYPE,txntype);
			if(txnType == common::IPN_GENERATEPAYORDER){
				ipnTxnDetails.TxnName = "InstaPay Sale TRX";
			}
			else if(txnType == common::IPN_REFUND){
				ipnTxnDetails.TxnName = "InstaPay Refund TRX";
			}
			else
				continue;

			// set the amount
			common::Amount amt;
			approvedTxnData.GetDataAmount(TAG_TXN_BASE_AMT,amt);
			ipnTxnDetails.Amount=amt.GetFormattedValue(common::Amount::PREFIX_CURR_SYMBOL_AND_SPACE);
			
			// set the tips
			approvedTxnData.GetDataBool(TAG_IPN_data_tip, ipnTxnDetails.tipped);
			if (ipnTxnDetails.tipped)
				approvedTxnData.GetDataString(TAG_IPN_data_paid_tip, ipnTxnDetails.TipsAmount);
			

			// set the date and time
			tm dateTime = {0};
			std::string mdate="",mtime="";
			approvedTxnData.GetDateTime(TAG_TXN_DATE_TIME, dateTime);
			FormatDateTime(&dateTime,mdate,mtime);
			ipnTxnDetails.Date = mdate;
			ipnTxnDetails.Time = mtime;

    		approvedTxnData.GetDataString(TAG_IPN_data_merchant_ref_number,ipnTxnDetails.MerchantRefNum);

			approvedTxnData.GetDataString(TAG_IPN_data_payer_address,ipnTxnDetails.PayerAdress);

			_view->AddIPNTrxDetails(ipnTxnDetails);
    	}
    }

private:
    int GetApprovedTransactionCount(){
    	int totalTxnCount = 0;
    	transaction::GenericDataContainer TxnDataContainer;

    	journal::IJournal* ljournal = AppComponents::getInstance()->getIPNJournal();
    	if (ljournal == NULL) {
    		DBGF_TRACE("jounral is not defined");
    		return 0;
    	}

    	if (ljournal->GetTxnCount(TXN_INFO_HOST_APPROVED|TXN_INFO_COMPLETED_OFFLINE, totalTxnCount,
    			TxnDataContainer) != SUCCESS) //--Abdelazeem--260524-- should take reversal of approved transactions as well //added completed offline to take offline transactions in consideration note if advice was approved both TXN_INFO_HOST_APPROVED and TXN_INFO_COMPLETED_OFFLINE are set
    		return 0;

    	return totalTxnCount;
    }

    int FetchApprovedTxn(transaction::GenericDataContainer& /*[in,out]*/ApprovedTxnData, bool &approvedAvailable,journal::Position pos)
    {
        int result = -1, totalCount = 0;

        approvedAvailable = false;

    	journal::IJournal* ljournal = AppComponents::getInstance()->getIPNJournal();
    	if (ljournal == NULL) {
    		DBGF_TRACE("jounral is not defined");
    		return 0;
    	}
        result = ljournal->Query(TXN_INFO_HOST_APPROVED , ApprovedTxnData, totalCount,pos);

        if(result != SUCCESS)
        {
            if((result == JOURNAL_NO_MATCHING_RECORD_FOUND)/* || (result == BENDIGO_JOURNAL_BATCH_EMPTY_ERROR)*/)
            {
                //ClearException();
                return SUCCESS;
            }

            ERROR_RETURN(result);
        }


        approvedAvailable = true;
        return SUCCESS;
    }

private:
	journal::IPNBatchTotals * m_pBatchTotals;
};

#endif /* SRC_FRAMEWORK_APPCOMPONENTS_FINANCIALTRANSACTIONS_REPORTRECEIPT_H_ */
