/*
 * ReportReceipttReceipt.h
 *
 *  Created on: Nov 10, 2018
 *      Author: Hisham Zaher
 */

#ifndef SRC_FRAMEWORK_APPCOMPONENTS_FINANCIALTRANSACTIONS_CONFIGREPORTT_H_
#define SRC_FRAMEWORK_APPCOMPONENTS_FINANCIALTRANSACTIONS_CONFIGREPORTT_H_


#include <string>
#include "Framework\AppComponents\FinancialTransactions\FinancialTransactionReceipt.h"
#include "Framework\Core\Card\Card.h"
#include "Framework\Core\Card\CardTags.h"
#include "Framework\Core\Shared\Common.h"
#include "Framework\AppComponents\Config\IConfigProvider.h"//--HSHM--071117--
#include "Framework\AppComponents\Config\keys.h"//--HSHM--071117--
#include "Framework\AppComponents\AppComponents.h"
#include "Framework\AppComponents\Card\MerchantTags.h"
#include "Framework\AppComponents\FinancialTransactions\Version.h"
#include <vector>
class ConfigReport : public FinancialTransactionReceipt
{
	std::string currencySymbol;
	std::string terminalAllowedServices;
	std::string dccOn;
	std::string mcc;
	std::string autoSettle;
	std::string domestic;
public:
	ConfigReport(std::string aHTMLFile): FinancialTransactionReceipt(aHTMLFile){
		m_pIssuerTotals=NULL;
		currencySymbol="";
		dccOn="";
		autoSettle ="";
		domestic="";
	};

	ConfigReport(std::string aHTMLFile,transaction::GenericDataContainer *pTDC): FinancialTransactionReceipt(aHTMLFile){
		m_pIssuerTotals=NULL;
		currencySymbol="";
		dccOn="";
		config::IConfigProvider* mConfigProvider = AppComponents::getInstance()->getConfig();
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
		std::string City="",Country="";
		if ((mConfigProvider->get(config::CONFIG_MERCHANT_CITY, City)==true) && (City != "NA"))
		{
			strConfigParam.clear();
			if ((mConfigProvider->get(config::CONFIG_MERCHANT_COUNTRY_AMEX, strConfigParam)==true) && (strConfigParam != "NA")){
				Country = strConfigParam;
			}
			City = City + " " + Country;
			pTDC->SetDataString(TAG_MER_CITY,City);

		}
		strConfigParam ="";
		if ((mConfigProvider->get(config::CONFIG_ACQUIRER_TERMINAL_ID, strConfigParam)==true) && (strConfigParam != "NA"))
		{
			pTDC->SetDataString(TAG_ACQ_M_TID,strConfigParam);
		}

		strConfigParam ="";
		if ((mConfigProvider->get(config::CONFIG_HOST_MERCHANT_CONFIG_CARD_ACCEPTOR_ID, strConfigParam)==true) && (strConfigParam != "NA"))
		{
			pTDC->SetDataString(TAG_ACQ_M_MID,strConfigParam);
		}

		strConfigParam ="";
		if ((mConfigProvider->get(config::CONFIG_TERMINAL_CURRENCY_NAME, strConfigParam)==true) && (strConfigParam != "NA"))
		{
			currencySymbol = strConfigParam;
		}

		strConfigParam ="";
		if ((mConfigProvider->get(config::CONFIG_TERMINAL_GLOBAL_SERVICES, strConfigParam)==true) && (strConfigParam != "NA"))
		{
			terminalAllowedServices = strConfigParam;
		}

		strConfigParam ="";
		if ((mConfigProvider->get(config::CONFIG_TERMINAL_DCC_ON, strConfigParam)==true) && (strConfigParam != "NA"))
		{
			dccOn = strConfigParam;
		}

		strConfigParam ="";
		if ((mConfigProvider->get(config::CONFIG_TERMINAL_MCC, strConfigParam)==true) && (strConfigParam != "NA"))
		{
			mcc = strConfigParam;
		}
		strConfigParam ="";
		if ((mConfigProvider->get(config::CONFIG_TERMINAL_AUTO_SETTLE_TIME, strConfigParam)==true) && (strConfigParam != "NA"))
		{
			autoSettle = strConfigParam;
		}
		strConfigParam ="";
		if ((mConfigProvider->get(config::CONFIG_TERMINAL_EGPBIN, strConfigParam)==true) && (strConfigParam != "0"))
		{
			domestic = strConfigParam;
		}

	};
    virtual ~ConfigReport(){};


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

    void BuildTrxDetials(){
    	config::ConfigManager* configManager = dynamic_cast<config::ConfigManager*>(AppComponents::getInstance()->getConfig());

    	_view->AddConfigService("<h3>HOST</h3>");

    	std::string connectionProfile = AppComponents::getInstance()->getNetworkProfile()->ApplyCurrentProfile();
    	size_t found = connectionProfile.find("com/");
    	if(found != std::string::npos){
    		std::string temp = connectionProfile.substr(found);
    		connectionProfile =  temp;
    	}
    	if(connectionProfile.find("ETH") != std::string::npos){
    		_view->AddConfigService("Access Point Name: ETH");

    		std::string ip = "",port="";
			configManager->get(connectionProfile+"/0/address", ip);
			configManager->get(connectionProfile+"/0/port", port);
			_view->AddConfigService("Access Point Name: "+ ip+":"+port,true);
    	}else{
    		std::string network = "",sVal="";
    		configManager->get(connectionProfile+"/0/network", network);
    		configManager->get(network+"/gprs_dial_str", sVal);
    		_view->AddConfigService("Access Point Name: "+ sVal);

    		sVal = "";
			configManager->get(network+"/apn", sVal);
			_view->AddConfigService("Static IP Address: "+ sVal,true);
    	}
    	int recCount = 0;
		std::vector<std::string> recordNames;

		bool ret = false;

		ret =configManager->getConfigRecordCount(config::CONFIG_CARD, recCount,recordNames);
		if(!ret)
			return;
		for(int i=0;i <recCount;i++ ){
			std::string sVal= "";
			configManager->getByIndex(config::CONFIG_CARD_CARD_NAME, sVal,i+1);

			_view->AddConfigService("<h3>"+ sVal +"</h3>");
			sVal ="";
			configManager->getByIndex(config::CONFIG_CARD_GLOBAL_SERVICES, sVal,i+1);
			_view->AddConfigService("Allowed Services: "+ sVal,true);

		}



    	std::string line="";
    	if(terminalAllowedServices.size() >common::SaleService){
    		if(terminalAllowedServices[common::SaleService] == '0')
    			line = "SALE:              NOT ALLOWED" ;
    		else if(terminalAllowedServices[common::SaleService] == '3')
				line = "SALE:       	SUPERVISOR ONLY" ;
    		else
				line = "SALE:              ALLOWED" ;
			_view->AddConfigService(line);
    	}
    	if(terminalAllowedServices.size() >common::PreAuthService){
			if(terminalAllowedServices[common::PreAuthService] == '0')
				line = "PREAUTH:           NOT ALLOWED" ;
			else if(terminalAllowedServices[common::PreAuthService] == '3')
				line = "PREAUTH:       	SUPERVISOR ONLY" ;
			else
				line = "PREAUTH:           ALLOWED" ;
			_view->AddConfigService(line);
		}
    	if(terminalAllowedServices.size() >common::CashService){
			if(terminalAllowedServices[common::CashService] == '0')
				line = "CASH:              NOT ALLOWED" ;
			else if(terminalAllowedServices[common::CashService] == '3')
				line = "CASH:       	SUPERVISOR ONLY" ;
			else
				line = "CASH:              ALLOWED" ;
			_view->AddConfigService(line);
		}
		if(terminalAllowedServices.size() >common::OfflineService){
			if(terminalAllowedServices[common::OfflineService] == '0')
				line = "OFFLINE:           NOT ALLOWED" ;
			else if(terminalAllowedServices[common::OfflineService] == '3')
				line = "OFFLINE:       	SUPERVISOR ONLY" ;
			else
				line = "PREAUTH:           ALLOWED" ;
			_view->AddConfigService(line);
		}
    	if(terminalAllowedServices.size() >common::RefundService){
    		if(terminalAllowedServices[common::RefundService] == '0')
    			line = "REFUND:            NOT ALLOWED" ;
    		else if(terminalAllowedServices[common::RefundService] == '3')
				line = "REFUND:       	SUPERVISOR ONLY" ;
    		else
    			line = "REFUND:            ALLOWED" ;
			_view->AddConfigService(line);
    	}
    	if(terminalAllowedServices.size() >common::BalanceInquiryService){
			if(terminalAllowedServices[common::BalanceInquiryService] == '0')
				line = "BALANCE INQUIRY:   NOT ALLOWED" ;
			else if(terminalAllowedServices[common::BalanceInquiryService] == '3')
				line = "BALANCE INQUIRY:SUPERVISOR ONLY" ;
			else
				line = "BALANCE INQUIRY:   ALLOWED" ;
			_view->AddConfigService(line);
		}
    	if(terminalAllowedServices.size() >common::VoidService){
			if(terminalAllowedServices[common::VoidService] == '0')
				line = "VOID:              NOT ALLOWED" ;
			else if(terminalAllowedServices[common::VoidService] == '3')
				line = "VOID:       	SUPERVISOR ONLY" ;
			else
				line = "VOID:              ALLOWED" ;
			_view->AddConfigService(line);
		}
    	if(terminalAllowedServices.size() >common::CheckLRCService){
    		if(terminalAllowedServices[common::CheckLRCService] == '0')
    			line = "DUPLICATE:         NOT ALLOWED" ;
    		else if(terminalAllowedServices[common::CheckLRCService] == '3')
				line = "DUPLICATE:     	SUPERVISOR ONLY" ;
    		else
				line = "DUPLICATE:         ALLOWED" ;
			_view->AddConfigService(line);
    	}
    	if(terminalAllowedServices.size() >common::KeyedService){
			if(terminalAllowedServices[common::KeyedService] == '0')
				line = "KEYED:            NOT ALLOWED" ;
			else if(terminalAllowedServices[common::KeyedService] == '3')
				line = "KEYED:       	  SUPERVISOR ONLY" ;
			else
				line = "KEYED:            ALLOWED" ;
			_view->AddConfigService(line);
		}
    	if(terminalAllowedServices.size() >common::CashService){
			if(terminalAllowedServices[common::CashService] == '0')
				line = "CASH:              NOT ALLOWED" ;
			else if(terminalAllowedServices[common::CashService] == '3')
				line = "CASH:       	SUPERVISOR ONLY" ;
			else
				line = "CASH:              ALLOWED" ;
			_view->AddConfigService(line);
		}
		if(terminalAllowedServices.size() >common::MultiplierService){
			if(terminalAllowedServices[common::MultiplierService] == '0')
				line = "MULTIPLIER:          NOT ALLOWED" ;
			else if(terminalAllowedServices[common::MultiplierService] == '3')
				line = "MULTIPLIER:       	SUPERVISOR ONLY" ;
			else
				line = "MULTIPLIER:          ALLOWED" ;
			_view->AddConfigService(line);
		}
    	if(terminalAllowedServices.size() >=common::ConsecutiveService){
    		if(terminalAllowedServices[common::ConsecutiveService] == '0')
    			line = "CONSECUTIVE:            NOT ALLOWED" ;
    		else if(terminalAllowedServices[common::ConsecutiveService] == '3')
				line = "CONSECUTIVE:       	SUPERVISOR ONLY" ;
    		else
    			line = "CONSECUTIVE:            ALLOWED" ;
			_view->AddConfigService(line);
    	}
    	if(terminalAllowedServices.size() >=common::InstallmentService){
			if(terminalAllowedServices[common::InstallmentService] == '0')
				line = "INSTALLMENT:   			NOT ALLOWED" ;
			else if(terminalAllowedServices[common::InstallmentService] == '3')
				line = "INSTALLMENT:		SUPERVISOR ONLY" ;
			else
				line = "INSTALLMENT:  		 ALLOWED" ;
			_view->AddConfigService(line);
		}

    	if(dccOn != "0"){
			line = "DCC:   		ALLOWED" ;
			_view->AddConfigService(line);
    	}else{
			line = "DCC:   		NOT ALLOWED" ;
			_view->AddConfigService(line);
    	}

    	if(mcc.size()>0){
			line = "MCC:   		"+ mcc ;
			_view->AddConfigService(line);
		}

    	if(std::stoi(autoSettle) >0){
    		line = "Auto Settlement:   		Allowed "+  autoSettle;
			_view->AddConfigService(line);
    	}else{
			line = "Auto Settlement:   		Not Allowed" ;
			_view->AddConfigService(line);
		}

    	if(domestic == "0"){
			line = "Domestic:   		ALLOWED 0" ;
			_view->AddConfigService(line);
		}else {
			line = "Domestic:   	NOT	ALLOWED 1" ;
			_view->AddConfigService(line);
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

			time_t t = time(0);
			struct tm *dateTime = ::localtime(&t);
			FormatDateTime(dateTime);
			//always set the date & time field
			_view->SetDateTime(m_strDate, m_strTime);
			_view->SetCurrneySymbole(currencySymbol);
			_view->SetSoftwareVersion(VERSION);

			BuildTrxDetials();

			//BuildTransactionType(m_strCurrentTransactionName);
			//BuildBatchTime(m_batchOpenTime,m_batchLastTime);
			//All receipt/report names are in uppercase
			//utility::toUpper(m_strCurrentTransactionName);


			//_view->SetTransactionType(m_strCurrentTransactionName);

			//_view->SetBatchTime(m_batchOpenTime,m_batchLastTime);


			/*int type = 0;
			GetTransactionType(type);
			if(type == common::DETAILED_REPORT){
				BuildTrxDetials();
			}


			BuildIssuersTotals();
*/
			BuildFooter();

			if(!OnAfterBuild())
				return false;

			return true;

	};
private:
	std::vector<journal::VFIIssuerTotals> * m_pIssuerTotals;
};




#endif /* SRC_FRAMEWORK_APPCOMPONENTS_FINANCIALTRANSACTIONS_REPORTRECEIPT_H_ */
