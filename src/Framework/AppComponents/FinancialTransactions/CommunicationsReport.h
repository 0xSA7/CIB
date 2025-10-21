/*
 * CommunicationsReport.h
 *
 *  Created on: Jin 08, 2020
 *      Author:Ahmed Elshal
 */

#ifndef SRC_FRAMEWORK_APPCOMPONENTS_FINANCIALTRANSACTIONS_COMUNICATIONSREPORTT_H_
#define SRC_FRAMEWORK_APPCOMPONENTS_FINANCIALTRANSACTIONS_COMUNICATIONSREPORTT_H_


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
class CommReport : public FinancialTransactionReceipt
{
	std::string currencySymbol;
public:
	CommReport(std::string aHTMLFile): FinancialTransactionReceipt(aHTMLFile){
		currencySymbol ="";
	};

	CommReport(std::string aHTMLFile,transaction::GenericDataContainer *pTDC): FinancialTransactionReceipt(aHTMLFile){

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
		/*if ((mConfigProvider->get(config::CONFIG_MERCHANT_CITY, strConfigParam)==true) && (strConfigParam != "NA"))
		{
			pTDC->SetDataString(TAG_MER_CITY,strConfigParam);

		}*/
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

	};
    virtual ~CommReport(){};


protected:

    void BuildTrxDetials(){
    	std::string IP="";
    	std::string port ="";

    	//VODAFONE
    	_view->AddTransactionItem("Vodafone","");

    	//TLS
    	AppComponents::getInstance()->getConfig()->get("com/con/CIB/GPRS/VODAFONE/SSL/0/address",IP);
    	AppComponents::getInstance()->getConfig()->get("com/con/CIB/GPRS/VODAFONE/SSL/0/port",port);
    	_view->AddTransactionItem("TLS",":"+IP+":"+port);

    	IP="";port="";
    	AppComponents::getInstance()->getConfig()->get("com/con/CIB/GPRS/VODAFONE/SSL/1/address",IP);
		AppComponents::getInstance()->getConfig()->get("com/con/CIB/GPRS/VODAFONE/SSL/1/port",port);
		_view->AddTransactionItem("",":"+IP+":"+port);

		//CLEAR
    	IP="";port="";
    	AppComponents::getInstance()->getConfig()->get("com/con/CIB/GPRS/VODAFONE/CLEAR/0/address",IP);
    	AppComponents::getInstance()->getConfig()->get("com/con/CIB/GPRS/VODAFONE/CLEAR/0/port",port);
    	_view->AddTransactionItem("CLEAR",":"+IP+":"+port);

    	IP="";port="";
    	AppComponents::getInstance()->getConfig()->get("com/con/CIB/GPRS/VODAFONE/CLEAR/1/address",IP);
		AppComponents::getInstance()->getConfig()->get("com/con/CIB/GPRS/VODAFONE/CLEAR/1/port",port);
		_view->AddTransactionItem("",":"+IP+":"+port);

		//DCC
    	IP="";port="";
    	AppComponents::getInstance()->getConfig()->get("com/con/CIB/GPRS/VODAFONE/DCC/CLEAR/0/address",IP);
    	AppComponents::getInstance()->getConfig()->get("com/con/CIB/GPRS/VODAFONE/DCC/CLEAR/0/port",port);
    	_view->AddTransactionItem("DCC",":"+IP+":"+port);

		//PARAMETER
    	IP="";port="";
    	AppComponents::getInstance()->getConfig()->get("com/con/CIB/GPRS/VODAFONE/TMS/0/address",IP);
    	AppComponents::getInstance()->getConfig()->get("com/con/CIB/GPRS/VODAFONE/TMS/0/port",port);
    	_view->AddTransactionItem("PARAMETER",":"+IP+":"+port);

    	//TMS
		IP="";port="";
		AppComponents::getInstance()->getConfig()->get("com/con/CIB/GPRS/VODAFONE/TMSAPP/0/address",IP);
		AppComponents::getInstance()->getConfig()->get("com/con/CIB/GPRS/VODAFONE/TMSAPP/0/port",port);
		_view->AddTransactionItem("TMS",":"+IP+":"+port);

		//UPG
    	IP="";port="";
    	AppComponents::getInstance()->getConfig()->get("com/con/CIB/GPRS/VODAFONE/UPG/0/address",IP);
    	AppComponents::getInstance()->getConfig()->get("com/con/CIB/GPRS/VODAFONE/UPG/0/port",port);
    	_view->AddTransactionItem("UPG",":"+IP+":"+port);

    	//RM
    	IP="";port="";
    	AppComponents::getInstance()->getConfig()->get("com/con/CIB/GPRS/VODAFONE/RM/0/address",IP);
    	AppComponents::getInstance()->getConfig()->get("com/con/CIB/GPRS/VODAFONE/RM/0/port",port);
    	_view->AddTransactionItem("GeoLocation",":"+IP+":"+port);

    	//MPGS
     	IP="";port="";
		AppComponents::getInstance()->getConfig()->get("com/con/CIB/GPRS/VODAFONE/MPGS/0/address",IP);
		AppComponents::getInstance()->getConfig()->get("com/con/CIB/GPRS/VODAFONE/MPGS/0/port",port);
       	_view->AddTransactionItem("MPGS",":"+IP+":"+port);

		//IPN
       	IP="";port="";
       	AppComponents::getInstance()->getConfig()->get("com/con/CIB/GPRS/VODAFONE/IPN/0/address",IP);
       	AppComponents::getInstance()->getConfig()->get("com/con/CIB/GPRS/VODAFONE/IPN/0/port",port);
       	_view->AddTransactionItem("Instapay",":"+IP+":"+port);

		_view->AddTransactionItem("","--------------");

		//ORANGE
    	_view->AddTransactionItem("Orange","");

    	//TLS
    	AppComponents::getInstance()->getConfig()->get("com/con/CIB/GPRS/ORANGE/SSL/0/address",IP);
    	AppComponents::getInstance()->getConfig()->get("com/con/CIB/GPRS/ORANGE/SSL/0/port",port);
    	_view->AddTransactionItem("TLS",":"+IP+":"+port);

    	IP="";port="";
    	AppComponents::getInstance()->getConfig()->get("com/con/CIB/GPRS/ORANGE/SSL/1/address",IP);
		AppComponents::getInstance()->getConfig()->get("com/con/CIB/GPRS/ORANGE/SSL/1/port",port);
		_view->AddTransactionItem("",":"+IP+":"+port);

		//CLEAR
    	IP="";port="";
    	AppComponents::getInstance()->getConfig()->get("com/con/CIB/GPRS/ORANGE/CLEAR/0/address",IP);
    	AppComponents::getInstance()->getConfig()->get("com/con/CIB/GPRS/ORANGE/CLEAR/0/port",port);
    	_view->AddTransactionItem("CLEAR",":"+IP+":"+port);

    	IP="";port="";
    	AppComponents::getInstance()->getConfig()->get("com/con/CIB/GPRS/ORANGE/CLEAR/1/address",IP);
		AppComponents::getInstance()->getConfig()->get("com/con/CIB/GPRS/ORANGE/CLEAR/1/port",port);
		_view->AddTransactionItem("",":"+IP+":"+port);

		//DCC
    	IP="";port="";
    	AppComponents::getInstance()->getConfig()->get("com/con/CIB/GPRS/ORANGE/DCC/CLEAR/0/address",IP);
    	AppComponents::getInstance()->getConfig()->get("com/con/CIB/GPRS/ORANGE/DCC/CLEAR/0/port",port);
    	_view->AddTransactionItem("DCC",":"+IP+":"+port);

		//PARAMETER
    	IP="";port="";
    	AppComponents::getInstance()->getConfig()->get("com/con/CIB/GPRS/ORANGE/TMS/0/address",IP);
    	AppComponents::getInstance()->getConfig()->get("com/con/CIB/GPRS/ORANGE/TMS/0/port",port);
    	_view->AddTransactionItem("PARAMETER",":"+IP+":"+port);

    	//TMS
		IP="";port="";
		AppComponents::getInstance()->getConfig()->get("com/con/CIB/GPRS/ORANGE/TMSAPP/0/address",IP);
		AppComponents::getInstance()->getConfig()->get("com/con/CIB/GPRS/ORANGE/TMSAPP/0/port",port);
		_view->AddTransactionItem("TMS",":"+IP+":"+port);

		//UPG
    	IP="";port="";
    	AppComponents::getInstance()->getConfig()->get("com/con/CIB/GPRS/ORANGE/UPG/0/address",IP);
    	AppComponents::getInstance()->getConfig()->get("com/con/CIB/GPRS/ORANGE/UPG/0/port",port);
    	_view->AddTransactionItem("UPG",":"+IP+":"+port);

    	//RM
    	IP="";port="";
    	AppComponents::getInstance()->getConfig()->get("com/con/CIB/GPRS/ORANGE/RM/0/address",IP);
    	AppComponents::getInstance()->getConfig()->get("com/con/CIB/GPRS/ORANGE/RM/0/port",port);
    	_view->AddTransactionItem("GeoLocation",":"+IP+":"+port);

    	//MPGS
     	IP="";port="";
		AppComponents::getInstance()->getConfig()->get("com/con/CIB/GPRS/ORANGE/MPGS/0/address",IP);
		AppComponents::getInstance()->getConfig()->get("com/con/CIB/GPRS/ORANGE/MPGS/0/port",port);
       	_view->AddTransactionItem("MPGS",":"+IP+":"+port);

       	//IPN
       	IP="";port="";
       	AppComponents::getInstance()->getConfig()->get("com/con/CIB/GPRS/ORANGE/IPN/0/address",IP);
       	AppComponents::getInstance()->getConfig()->get("com/con/CIB/GPRS/ORANGE/IPN/0/port",port);
       	_view->AddTransactionItem("Instapay",":"+IP+":"+port);

		_view->AddTransactionItem("","--------------");

		//ETISALAT
    	_view->AddTransactionItem("ETISALAT","");

    	//TLS
    	AppComponents::getInstance()->getConfig()->get("com/con/CIB/GPRS/ETISALAT/SSL/0/address",IP);
    	AppComponents::getInstance()->getConfig()->get("com/con/CIB/GPRS/ETISALAT/SSL/0/port",port);
    	_view->AddTransactionItem("TLS",":"+IP+":"+port);

    	IP="";port="";
    	AppComponents::getInstance()->getConfig()->get("com/con/CIB/GPRS/ETISALAT/SSL/1/address",IP);
		AppComponents::getInstance()->getConfig()->get("com/con/CIB/GPRS/ETISALAT/SSL/1/port",port);
		_view->AddTransactionItem("",":"+IP+":"+port);

		//CLEAR
    	IP="";port="";
    	AppComponents::getInstance()->getConfig()->get("com/con/CIB/GPRS/ETISALAT/CLEAR/0/address",IP);
    	AppComponents::getInstance()->getConfig()->get("com/con/CIB/GPRS/ETISALAT/CLEAR/0/port",port);
    	_view->AddTransactionItem("CLEAR",":"+IP+":"+port);

    	IP="";port="";
    	AppComponents::getInstance()->getConfig()->get("com/con/CIB/GPRS/ETISALAT/CLEAR/1/address",IP);
		AppComponents::getInstance()->getConfig()->get("com/con/CIB/GPRS/ETISALAT/CLEAR/1/port",port);
		_view->AddTransactionItem("",":"+IP+":"+port);

		//DCC
    	IP="";port="";
    	AppComponents::getInstance()->getConfig()->get("com/con/CIB/GPRS/ETISALAT/DCC/CLEAR/0/address",IP);
    	AppComponents::getInstance()->getConfig()->get("com/con/CIB/GPRS/ETISALAT/DCC/CLEAR/0/port",port);
    	_view->AddTransactionItem("DCC",":"+IP+":"+port);

		//PARAMETER
    	IP="";port="";
    	AppComponents::getInstance()->getConfig()->get("com/con/CIB/GPRS/ETISALAT/TMS/0/address",IP);
    	AppComponents::getInstance()->getConfig()->get("com/con/CIB/GPRS/ETISALAT/TMS/0/port",port);
    	_view->AddTransactionItem("PARAMETER",":"+IP+":"+port);

    	//TMS
		IP="";port="";
		AppComponents::getInstance()->getConfig()->get("com/con/CIB/GPRS/ETISALAT/TMSAPP/0/address",IP);
		AppComponents::getInstance()->getConfig()->get("com/con/CIB/GPRS/ETISALAT/TMSAPP/0/port",port);
		_view->AddTransactionItem("TMS",":"+IP+":"+port);

		//UPG
    	IP="";port="";
    	AppComponents::getInstance()->getConfig()->get("com/con/CIB/GPRS/ETISALAT/UPG/0/address",IP);
    	AppComponents::getInstance()->getConfig()->get("com/con/CIB/GPRS/ETISALAT/UPG/0/port",port);
    	_view->AddTransactionItem("UPG",":"+IP+":"+port);

     	//RM
        IP="";port="";
        AppComponents::getInstance()->getConfig()->get("com/con/CIB/GPRS/ETISALAT/RM/0/address",IP);
        AppComponents::getInstance()->getConfig()->get("com/con/CIB/GPRS/ETISALAT/RM/0/port",port);
       	_view->AddTransactionItem("GeoLocation",":"+IP+":"+port);

    	//MPGS
     	IP="";port="";
		AppComponents::getInstance()->getConfig()->get("com/con/CIB/GPRS/ETISALAT/MPGS/0/address",IP);
		AppComponents::getInstance()->getConfig()->get("com/con/CIB/GPRS/ETISALAT/MPGS/0/port",port);
       	_view->AddTransactionItem("MPGS",":"+IP+":"+port);

		//IPN
       	IP="";port="";
       	AppComponents::getInstance()->getConfig()->get("com/con/CIB/GPRS/ETISALAT/IPN/0/address",IP);
       	AppComponents::getInstance()->getConfig()->get("com/con/CIB/GPRS/ETISALAT/IPN/0/port",port);
       	_view->AddTransactionItem("Instapay",":"+IP+":"+port);

    }

	bool ConstructReport(){
		if(m_pTxnDataCtr == NULL)
			return false;

		if(!CreateNewReport())
			return false;

		if(!OnBeforeBuild())
			return false;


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
private:
};




#endif /* SRC_FRAMEWORK_APPCOMPONENTS_FINANCIALTRANSACTIONS_COMUNICATIONSREPORTT_H_ */
