/*
 * IPNTransaction.cpp
 *
 *  Created on: May 22, 2024
 *      Author: MKK
 */

#include "IPNTransaction.h"

#include "Framework\Presentation\Controllers\StatusVC.h"
#include "Framework/Presentation/Controllers/AlertYesNoViewController.h"

#include "Framework\AppComponents\IPNTransactions\IPNTransactionReceipt.h"
#include <string>
#include <cstring>


#include <iostream>
#include <cstdlib>

#include "Framework\AppComponents\Acquirer\AcquirerTags.h"
#include "Framework/AppComponents/Acquirer/IPN_tags.h"
#include "Framework/AppComponents/Card/MerchantTags.h"

#include "Framework\AppComponents\Acquirer\IAcquirer.h"
//#include "Framework\AppComponents\FinancialTransactions\ISOLogsReceipt.h"
#include "Framework\AppComponents\Config\keys_config.h"
#include "Framework\AppComponents\AppComponents.h"
#include "Flows/WorkingKeyFlow.h"
namespace vfiafc {

IPNTransaction::IPNTransaction(transaction::GenericDataContainer * dataContainer) {
	// TODO Auto-generated constructor stub
	InitDataContainer(dataContainer);
	m_pTxnDC = dataContainer;
}

IPNTransaction::~IPNTransaction() {
	// TODO Auto-generated destructor stub
}
void IPNTransaction::InitDataContainer(transaction::GenericDataContainer * dataContainer){

	std::string txnId;
	GenerateTransactionID(txnId);
	// This transaction ID should be unique for every transaction, as journal is depended on this.
	dataContainer->SetDataString(TAG_TXN_ID, txnId);

	dataContainer->SetDataString(TAG_ACQ_HOST_BUSINESS_DAY, "1231");

    config::IConfigProvider* mConfigProvider=AppComponents::getInstance()->getConfig();
    std::string strConfigParam;
    if ((mConfigProvider->get(std::string(config::CONFIG_IPN_MID), strConfigParam)==true) && (strConfigParam != "NA")){
    	dataContainer->SetDataString(TAG_IPN_merchant_id,strConfigParam);
    }
    strConfigParam.clear();
    if ((mConfigProvider->get(std::string(config::CONFIG_IPN_TID), strConfigParam)==true) && (strConfigParam != "NA")){
    	dataContainer->SetDataString(TAG_IPN_terminal_id,strConfigParam);
    }
    strConfigParam.clear();
    if ((mConfigProvider->get(std::string(config::CONFIG_HOST_MERCHANT_CONFIG_CARD_ACCEPTOR_ID), strConfigParam)==true) && (strConfigParam != "NA")){
    	dataContainer->SetDataString(TAG_ACQ_M_MID,strConfigParam);
    }
    strConfigParam.clear();
    if ((mConfigProvider->get(std::string(config::CONFIG_ACQUIRER_TERMINAL_ID), strConfigParam)==true) && (strConfigParam != "NA")){
    	dataContainer->SetDataString(TAG_ACQ_M_TID,strConfigParam);
    }




	//Merchant name and address
	std::string MerchName="";
	std::string MerchNameOnly="";
	std::string MerchAddress="";
	std::string MerchCity ="";
	std::string MerchCountry ="";
	mConfigProvider->get(config::CONFIG_MERCHANT_MERCHANT_NAME, MerchName);
	mConfigProvider->get(config::CONFIG_MERCHANT_MERCHANT_ADDRESS, MerchAddress);
	mConfigProvider->get(config::CONFIG_MERCHANT_CITY, MerchCity);
	mConfigProvider->get(config::CONFIG_MERCHANT_COUNTRY_AMEX, MerchCountry);
	MerchCity = MerchCity + " " + MerchCountry;
	MerchName+="\n"+MerchAddress+"\n"+MerchCity;

	dataContainer->SetDataString(TAG_MER_NAME, MerchName);

	time_t t = time(0);
	struct tm *dateTime = ::localtime(&t);
	dataContainer->SetDateTime(TAG_TXN_DATE_TIME, *dateTime);

}
bool IPNTransaction::PrintCopy(transaction::GenericDataContainer *transactionDataParam, bool customer)
{
	transaction::GenericDataContainer *transactionData = transactionDataParam;
	IPNTransactionReceipt receiptCopy("IPN_TRX_RCPT.html");
	receiptCopy.SetTransactionDataContainer(transactionData);

	if(customer)
		receiptCopy.SetCustomerCopy(true);
	else
		receiptCopy.SetCustomerCopy(false);

	receiptCopy.execute();

	return true;
}

void IPNTransaction::PrintMerchantCopy(){
	PrintCopy(m_pTxnDC, false);
}

void IPNTransaction::PrintCustomerCopy(){
	if(ConfirmCustCopy()){
		PrintCopy(m_pTxnDC, true);
	}
}

bool IPNTransaction::ConfirmCustCopy()
{
	generic::AlertYesNoViewController vc;
	vc.setTitle("Customer Copy");
	vc.setHeader("Customer Copy");
	vc.setMessage("Print Customer Copy?");
	vc.execute();

	if(vc.getReturnType() == VC_EVT_RET_YES)
	{
		return true;
	}
	return false;
}

void IPNTransaction::showProgress(const std::string &header , const std::string &message ){

	std::string lTrxName;
	m_pTxnDC->GetDataString(TAG_TXN_TRN_NAME, lTrxName);

	generic::StatusVC::displayWaitingStatus(lTrxName,
			header,
			message);
}

void IPNTransaction::GenerateTransactionID(std::string &txnId){
	time_t t = time(0);
	struct tm *dateTime = ::localtime(&t);
	//assert(dateTime != NULL);
	if(dateTime == NULL)
		return;
	// DDMMYYYYHHMMSS + random number
	std::ostringstream ss;
	ss << dateTime->tm_mday << dateTime->tm_mon << dateTime->tm_year
		<< dateTime->tm_hour << dateTime->tm_min << dateTime->tm_sec << rand();

	txnId = ss.str();
	DBGF_TRACE("TAG_TXN_SEQ_ID: %s", ss.str().c_str());
}

bool IPNTransaction::askPrintCopy(std::string copy){
	generic::AlertYesNoViewController vc;
	vc.setTitle(copy+" Copy");
	vc.setHeader("Confirmation");
	vc.setMessage("Print "+copy+" Copy?");
	vc.execute();
    bool res=false;
	if(vc.getReturnType() == VC_EVT_RET_YES)
	{
		res= true;
	}

	return res;
}

bool IPNTransaction::UpdateTxnInfo()
{
	if(!m_pTxnDC)
		return false;

	int hostDecision = 0;
	m_pTxnDC->GetDataInt(TAG_TXN_HOST_DECISION, hostDecision);
	DBGF_TRACE("Update txn info. HostDecision %d", hostDecision);

	//Getting Card Response also

	long txnInfo = 0L;
	m_pTxnDC->GetDataLong(TAG_TXN_INFO, txnInfo);
	switch(hostDecision)
	{
	case HOST_APPROVED:
		txnInfo |= TXN_INFO_COMPLETED_ONLINE | TXN_INFO_HOST_APPROVED;
		break;

	case HOST_DECLINED:
		txnInfo |= TXN_INFO_COMPLETED_ONLINE | TXN_INFO_HOST_DECLINED;
		break;

	case PROCESS_SIGNATURE:
		txnInfo |= TXN_INFO_COMPLETED_ONLINE | TXN_INFO_HOST_APPROVED | TXN_INFO_CVM_SIGNATURE;
		break;
	}

	m_pTxnDC->SetDataLong(TAG_TXN_INFO, txnInfo);

	return true;
}
bool IPNTransaction::execute(int& extendedError){
	  DBGF_TRACE("IPNTransaction::execute");

	    int result=-1;
	    IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();

		DBGF_TRACE("Check acquirer");
		if (acquirer == NULL)
		{
		    DBGF_TRACE("Acquirer is not setup");
		    return false;
		}
	    std::map<std::string, std::string> searchContext;
		//get ping HOST id

		config::ConfigManager* m_ConfigManager=reinterpret_cast<config::ConfigManager*> (AppComponents::getInstance()->getConfig());
		if(!m_ConfigManager)
			return false;

		m_pTxnDC->SetDataInt(TAG_TXN_TRN_STATUS, common::INITIAL);

		DBGF_TRACE("IPNTransaction before processIPN");
		 result = acquirer->ProcessIPN(*m_pTxnDC);

		UpdateTxnInfo();
		extendedError = result;

		return (result == 0);

}


void IPNTransaction::commit(){ // to be edited

	 std::string lSysref;

	 transaction::GenericDataContainer AdviceTxnData;
	 int result=0;
	 int txnStatus=-1;
	 int totalCount=-1;

	 m_pTxnDC->GetDataString(TAG_IPN_transactionId,lSysref);

	 m_pTxnDC->GetDataInt(TAG_TXN_TRN_STATUS,txnStatus);

	journal::IJournal* journal = AppComponents::getInstance()->getIPNJournal();
	//check if the transaction is already saved
	std::map<std::string, std::string> txnReference;
	int txnType;
	m_pTxnDC->GetDataInt(TAG_TXN_TRN_TYPE, txnType);
	txnReference[TAG_TXN_TRN_TYPE] = std::to_string(txnType);
	txnReference[TAG_IPN_transactionId]=lSysref;

	txnReference[TAG_TXN_TRN_STATUS] = txnStatus;


	if (((result = journal->GetTxn(txnReference, AdviceTxnData, totalCount))
			!= SUCCESS)||(totalCount=0)) {
		//then update
		journal->Update(*m_pTxnDC);
	}
}

bool IPNTransaction::PrintIPNDuplicate()
{
	if(m_pTxnDC)
		return PrintDuplicate(m_pTxnDC);
	return false;
}
bool IPNTransaction::PrintDuplicate(transaction::GenericDataContainer *transactionDataParam)
{
	transaction::GenericDataContainer *transactionData = transactionDataParam;
	int isDCC = 0;
	transactionData->GetDataInt(TAG_TXN_IS_DCC,isDCC);
	std::string resFile ="IPN_TRX_RCPT.html";

	IPNTransactionReceipt receiptMerchantCopy(resFile);
	receiptMerchantCopy.SetTransactionDataContainer(transactionData);
	receiptMerchantCopy.SetCustomerCopy(false);
	receiptMerchantCopy.SetDuplicate(true);
	//receiptMerchantCopy.getCustomerPhone();
	receiptMerchantCopy.execute();
//	receiptMerchantCopy.PrintReceiptToPNG();
	return true;
}


} /* namespace RefPayApp */
