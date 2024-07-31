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
#include "version.h"
#include <vector>
#include <sysinfo/sysinfo.h>
#define MAX_INSTALLMENT 20
class ConfigReport : public FinancialTransactionReceipt
{
	std::string currencySymbol;
	std::string terminalAllowedServices;
	std::string dccOn;
	std::string mcc;
	std::string autoSettle;
	std::string domestic;
	std::string UPG;
	std::string Geo;
public:
	ConfigReport(std::string aHTMLFile): FinancialTransactionReceipt(aHTMLFile){
		currencySymbol="";
		dccOn="";
		autoSettle ="";
		domestic="";
		UPG = "";
		Geo="";
	};

	ConfigReport(std::string aHTMLFile,transaction::GenericDataContainer *pTDC): FinancialTransactionReceipt(aHTMLFile){

		currencySymbol="";
		dccOn="";
		UPG="";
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
		if ((mConfigProvider->get(config::CONFIG_TERMINAL_AUTO_SETTLE_TIME, strConfigParam)==true) /*&& (strConfigParam != "NA")*/)
		{
			autoSettle = strConfigParam;
		}
		strConfigParam ="";
		if ((mConfigProvider->get(config::CONFIG_TERMINAL_EGPBIN, strConfigParam)==true) && (strConfigParam != "0"))
		{
			domestic = strConfigParam;
		}

		strConfigParam ="";
		if ((mConfigProvider->get(config::CONFIG_TERMINAL_UPGON, strConfigParam)==true) && (strConfigParam != "NA"))
		{
			UPG = strConfigParam;
		}
		strConfigParam ="";
		if ((mConfigProvider->get(config::CONFIG_TERMINAL_GEOLOCATION_ON, strConfigParam)== true) && (strConfigParam != "NA"))
		{
			Geo = strConfigParam;
		}
	};
    virtual ~ConfigReport(){};



protected:
        void BuildTrxDetials(){
        	config::ConfigManager* configManager = dynamic_cast<config::ConfigManager*>(AppComponents::getInstance()->getConfig());

        	_view->AddConfigService("<h3>HOST</h3>","");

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

			// Global Services
			std::string service="";
			if(terminalAllowedServices.size() >common::SaleService){
				if(terminalAllowedServices[common::SaleService] == '0')
					service = "NOT ALLOWED" ;
				else if(terminalAllowedServices[common::SaleService] == '3')
					service = "SUPERVISOR ONLY" ;
				else
					service = "ALLOWED" ;
				_view->AddTransactionItem("SALE:",service);
			}

			if(terminalAllowedServices.size() >common::PreAuthService){
				if(terminalAllowedServices[common::PreAuthService] == '0')
					service = "NOT ALLOWED" ;
				else if(terminalAllowedServices[common::PreAuthService] == '3')
					service = "SUPERVISOR ONLY" ;
				else
					service = "ALLOWED" ;
				_view->AddTransactionItem("PREAUTH:",service);
			}
			if(terminalAllowedServices.size() >common::CashService){
				if(terminalAllowedServices[common::CashService] == '0')
					service = "NOT ALLOWED" ;
				else if(terminalAllowedServices[common::CashService] == '3')
					service = "SUPERVISOR ONLY" ;
				else
					service = "ALLOWED" ;
				_view->AddTransactionItem("CASH:",service);
			}

			if(terminalAllowedServices.size() >common::OfflineService){
				if(terminalAllowedServices[common::OfflineService] == '0')
					service = "NOT ALLOWED" ;
				else if(terminalAllowedServices[common::OfflineService] == '3')
					service = "SUPERVISOR ONLY" ;
				else
					service = "ALLOWED" ;
				_view->AddTransactionItem("OFFLINE:",service);
			}
			if(terminalAllowedServices.size() >common::RefundService){
				if(terminalAllowedServices[common::RefundService] == '0')
					service = "NOT ALLOWED" ;
				else if(terminalAllowedServices[common::RefundService] == '3')
					service = "SUPERVISOR ONLY" ;
				else
					service = "ALLOWED" ;
				_view->AddTransactionItem("REFUND:",service);
			}

			if(terminalAllowedServices.size() >common::BalanceInquiryService){
				if(terminalAllowedServices[common::BalanceInquiryService] == '0')
					service = "NOT ALLOWED" ;
				else if(terminalAllowedServices[common::BalanceInquiryService] == '3')
					service = "SUPERVISOR ONLY" ;
				else
					service = "ALLOWED" ;
				_view->AddTransactionItem("BALANCE INQUIRY:",service);
			}
			if(terminalAllowedServices.size() >common::VoidService){
				if(terminalAllowedServices[common::VoidService] == '0')
					service = "NOT ALLOWED" ;
				else if(terminalAllowedServices[common::VoidService] == '3')
					service = "SUPERVISOR ONLY" ;
				else
					service = "ALLOWED" ;
				_view->AddTransactionItem("VOID:",service);
			}

			if(terminalAllowedServices.size() >common::CheckLRCService){
				if(terminalAllowedServices[common::CheckLRCService] == '0')
					service = "NOT ALLOWED" ;
				else if(terminalAllowedServices[common::CheckLRCService] == '3')
					service = "SUPERVISOR ONLY" ;
				else
					service = "ALLOWED" ;
				_view->AddTransactionItem("DUPLICATE:",service);
			}
			if(terminalAllowedServices.size() >common::KeyedService){
				if(terminalAllowedServices[common::KeyedService] == '0')
					service = "NOT ALLOWED" ;
				else if(terminalAllowedServices[common::KeyedService] == '3')
					service = "SUPERVISOR ONLY" ;
				else
					service = "ALLOWED" ;
				_view->AddTransactionItem("KEYED:",service);
			}
			if(terminalAllowedServices.size() >common::CashService){
				if(terminalAllowedServices[common::CashService] == '0')
					service = "NOT ALLOWED" ;
				else if(terminalAllowedServices[common::CashService] == '3')
					service = "SUPERVISOR ONLY" ;
				else
					service = "ALLOWED" ;
				_view->AddTransactionItem("CASH:",service);
			}
			if(terminalAllowedServices.size() >common::MultiplierService){
				if(terminalAllowedServices[common::MultiplierService] == '0')
					service = "NOT ALLOWED" ;
				else if(terminalAllowedServices[common::MultiplierService] == '3')
					service = "SUPERVISOR ONLY" ;
				else
					service = "ALLOWED" ;
				_view->AddTransactionItem("MULTIPLIER:",service);
			}
			if(terminalAllowedServices.size() >=common::ConsecutiveService){
				if(terminalAllowedServices[common::ConsecutiveService] == '0')
					service = "NOT ALLOWED" ;
				else if(terminalAllowedServices[common::ConsecutiveService] == '3')
					service = "SUPERVISOR ONLY" ;
				else
					service = "ALLOWED" ;
				_view->AddTransactionItem("CONSECUTIVE:",service);
			}
			if(terminalAllowedServices.size() >=common::InstallmentService){
				if(terminalAllowedServices[common::InstallmentService] == '0')
					service = "NOT ALLOWED" ;
				else if(terminalAllowedServices[common::InstallmentService] == '3')
					service = "SUPERVISOR ONLY" ;
				else
					service = "ALLOWED" ;
				_view->AddTransactionItem("INSTALLMENT:",service);
			}else{
				_view->AddTransactionItem("INSTALLMENT:","NOT ALLOWED");
			}

			if(dccOn != "0"){
				_view->AddTransactionItem("DCC:","ALLOWED");
			}else{
				_view->AddTransactionItem("DCC:","NOT ALLOWED");
			}

			if(mcc.size()>0){
				_view->AddTransactionItem("MCC:",mcc);
			}

			if(autoSettle != "NA" && autoSettle.length() >0){
				_view->AddTransactionItem("Auto Settlement:","Allowed "+  autoSettle);
			}else{
				_view->AddTransactionItem("Auto Settlement:","Not Allowed");
			}

			if(domestic == "0"){
				_view->AddTransactionItem("Domestic:","ALLOWED 0");
			}else {
				_view->AddTransactionItem("Domestic:","NOT	ALLOWED 1");
			}


			for (int i = 1;i<MAX_INSTALLMENT;i++){
				std::string data="";
				if(AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_INS+std::to_string(i),data) && data!= "NA" && data.length()>0){
					_view->AddTransactionItem("Cambain:",data);
					data.clear();
				}else{
					break;
				}
			}

			if(UPG != "0"){
				_view->AddTransactionItem("UPG:","ALLOWED");
				std::string UPGTermID="", UPGMerID="";
				AppComponents::getInstance()->getConfig()->get(config::CONFIG_ACQUIRER_UPGTERMID,UPGTermID);
				AppComponents::getInstance()->getConfig()->get(config::CONFIG_HOST_MERCHANT_CONFIG_UPGMERID,UPGMerID);
				_view->AddTransactionItem("UPG TERMID:",UPGTermID);
				_view->AddTransactionItem("UPG MERID:",UPGMerID);
			}else{
				_view->AddTransactionItem("UPG:","NOT ALLOWED");
			}

			if(Geo!="0")
			{
				_view->AddTransactionItem("GEO Location:","ALLOWED");
			}
			else
			{
				_view->AddTransactionItem("GEO Location:","NOT ALLOWED");

			}


			std::string serial="";
			AppComponents::getInstance()->getConfig()->get(config::CONFIG_HOST_MERCHANT_CONFIG_SIM1_SERIAL,serial);
			_view->AddTransactionItem("SIM 1:",serial);

			serial="";
			AppComponents::getInstance()->getConfig()->get(config::CONFIG_HOST_MERCHANT_CONFIG_SIM2_SERIAL,serial);
			_view->AddTransactionItem("SIM 2:",serial);

			std::string swVer= "";
			AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_SW_VER,swVer);
			_view->AddTransactionItem("TMS VERSION:",swVer);


			serial ="";
			vfisysinfo::sysGetPropertyString(vfisysinfo::SYS_PROP_HW_SERIALNO,serial);
			_view->AddTransactionItem("POS Serial:",serial);

			serial ="";
			AppComponents::getInstance()->getConfig()->get(config::CONFIG_IPN_ENABLED,serial);
			if (serial == "1")
				_view->AddTransactionItem("Insatpay SALE:","ALLOWED");
			else
				_view->AddTransactionItem("Insatpay SALE:","NOT ALLOWED");
			

			serial ="";
			AppComponents::getInstance()->getConfig()->get(config::CONFIG_IPN_REFUND_ENABLED,serial);
			
			if (serial == "1" || serial == "2")
				_view->AddTransactionItem("Insatpay REFUND:","ALLOWED");
			else
				_view->AddTransactionItem("Insatpay REFUND:","NOT ALLOWED");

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
			_view->SetSoftwareVersion(SOFTWARE_VERSION);

			BuildTrxDetials();

			BuildFooter();

			if(!OnAfterBuild())
				return false;

			return true;

	};
};




#endif /* SRC_FRAMEWORK_APPCOMPONENTS_FINANCIALTRANSACTIONS_REPORTRECEIPT_H_ */
