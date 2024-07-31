/*
 * ReportReceipttReceipt.h
 *
 *  Created on: Nov 10, 2018
 *      Author: Hisham Zaher
 */

#ifndef SRC_FRAMEWORK_APPCOMPONENTS_FINANCIALTRANSACTIONS_PASSWORDSREPORTT_H_
#define SRC_FRAMEWORK_APPCOMPONENTS_FINANCIALTRANSACTIONS_PASSWORDSREPORTT_H_


#include <string>
#include "Framework\AppComponents\FinancialTransactions\FinancialTransactionReceipt.h"
#include "Framework\Core\Card\Card.h"
#include "Framework\Core\Card\CardTags.h"
#include "Framework\Core\Shared\Common.h"
#include "Framework\AppComponents\Config\IConfigProvider.h"//--HSHM--071117--
#include "Framework\AppComponents\Config\keys.h"//--HSHM--071117--
#include "Framework\AppComponents\AppComponents.h"
#include "Framework\AppComponents\Card\MerchantTags.h"
#include <vector>
class PasswordsReport : public FinancialTransactionReceipt
{

public:
	PasswordsReport(std::string aHTMLFile): FinancialTransactionReceipt(aHTMLFile){

	};

	PasswordsReport(std::string aHTMLFile,transaction::GenericDataContainer *pTDC): FinancialTransactionReceipt(aHTMLFile){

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


	};
    virtual ~PasswordsReport(){};


protected:

    void BuildTrxDetials(){
    	std::string password="";
    	std::string line ="";

    	AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_PURCHASE_PWD,password);
    	line = "SALE:				"+ password ;
		_view->AddConfigService(line);


		password="";
		line ="";
		AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_VOID_PWD,password);
		line = "VOID:				"+ password ;
		_view->AddConfigService(line);


		password="";
		line ="";
		AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_REFUND_PWD,password);
		line = "REFUND:			    "+ password ;
		_view->AddConfigService(line);

		password="";
		line ="";
		AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_PREAUTH_PWD,password);
		line = "PREAUTH:		    "+ password ;
		_view->AddConfigService(line);


		password="";
		line ="";
		AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_OFFLINE_PWD,password);
		line = "OFFLINE SALE:	    "+ password ;
		_view->AddConfigService(line);

		password="";
		line ="";
		AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_COMPLETION_PWD,password);
		line = "SALE COMPLETION:	"+ password ;
		_view->AddConfigService(line);

		password="";
		line ="";
		AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_INSTALLMENT_PWD,password);
		line = "INSTALLMENT:	    "+ password ;
		_view->AddConfigService(line);

		password="";
		line ="";
		AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_SUPER_PWD,password);
		line = "FUNCTION:		    "+ password ;
		_view->AddConfigService(line);

		password="";
		line ="";
		AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_SETTLE_PWD,password);
		line = "XMT:	    		"+ password ;
		_view->AddConfigService(line);

		password="";
		line ="";
		AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_MANUAL_PWD,password);
		line = "KEYED:	    		"+ password ;
		_view->AddConfigService(line);
		
		password="";
		line ="";
		AppComponents::getInstance()->getConfig()->get(config::CONFIG_IPN_REFUND_PWD,password);
		line = "Instapay REFUND:	    		"+ password ;
		_view->AddConfigService(line);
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


		BuildTrxDetials();


		BuildFooter();

		if(!OnAfterBuild())
			return false;

		return true;
	};
private:
};




#endif /* SRC_FRAMEWORK_APPCOMPONENTS_FINANCIALTRANSACTIONS_REPORTRECEIPT_H_ */
