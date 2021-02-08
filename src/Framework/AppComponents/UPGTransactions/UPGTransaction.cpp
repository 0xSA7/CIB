/*
 * UPGTransaction.cpp
 *
 *  Created on: Sep 8, 2019
 *      Author: Lenovo
 */

#include "UPGTransaction.h"
#include "Framework\Presentation\Controllers\StatusVC.h"
#include "Framework/Presentation/Controllers/AlertYesNoViewController.h"

#include "Framework\AppComponents\UPGTransactions\UPGTransactionReceipt.h"
#include <string>
#include <cstring>


#include <iostream>
#include <cstdlib>

#include "Framework\AppComponents\Acquirer\AcquirerTags.h"
#include "Framework\AppComponents\Acquirer\UPG_Tags.h"

#include "Framework\AppComponents\Acquirer\IAcquirer.h"
//#include "Framework\AppComponents\FinancialTransactions\ISOLogsReceipt.h"
#include "Framework\AppComponents\Config\keys_config.h"
#include "Framework\AppComponents\AppComponents.h"
#include "Framework\Core\Shared\TransactionInfo.h"
namespace vfiafc {

UPGTransaction::UPGTransaction(transaction::GenericDataContainer * dataContainer) {
	// TODO Auto-generated constructor stub
	InitDataContainer(dataContainer);
	m_pTxnDC = dataContainer;
}

UPGTransaction::~UPGTransaction() {
	// TODO Auto-generated destructor stub
}
void UPGTransaction::InitDataContainer(transaction::GenericDataContainer * dataContainer){
	std::string txnId;
			GenerateTransactionID(txnId);
			// This transaction ID should be unique for every transaction, as journal is depend on this.
			dataContainer->SetDataString(TAG_TXN_ID, txnId);


			dataContainer->SetDataString(TAG_ACQ_HOST_BUSINESS_DAY, "1231");
			std::string lData;


			lData.clear();
			AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_TERMINAL_UPGHASHKEY), lData);
			dataContainer->SetDataString(TAG_UPG_HASHKEY,lData);

			//dataContainer->SetDataString(TAG_UPG_HASHKEY,"37323737383237372D376232302D343264312D623133312D326336393265656435373034"/*"61646165336630632D366361372D343737362D613361352D396164363735383837313764"*/);

			lData.clear();
			AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_HOST_MERCHANT_CONFIG_UPGMERID), lData);
			dataContainer->SetDataString(TAG_UPG_MerchantId,lData);
			//dataContainer->SetDataString(TAG_UPG_MerchantId,"10354064914"/*"10000001111"*/);

			//needed to print qnb MID
			lData.clear();
			AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_HOST_MERCHANT_CONFIG_CARD_ACCEPTOR_ID), lData);
			dataContainer->SetDataString(TAG_ACQ_M_MID,lData);

			lData.clear();
			AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_ACQUIRER_UPGTERMID), lData);
			dataContainer->SetDataString(TAG_UPG_TerminalId,lData);


			//needed to print qnb TID
			lData.clear();
			AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_ACQUIRER_TERMINAL_ID), lData);
			dataContainer->SetDataString(TAG_ACQ_M_TID,lData);
			//dataContainer->SetDataString(TAG_UPG_TerminalId,"51942799"/*"100027"*/);
			//set transaction start time
			time_t t = time(0);
			struct tm *dateTime = ::localtime(&t);
			dataContainer->SetDateTime(TAG_TXN_DATE_TIME, *dateTime);
			char buffer[12 + 1] = { 0 };
			memset(buffer,0,sizeof(buffer));
			DBGF_TRACE("Day:%d Mon:%d year:%d  HH:%d MM:%d SS:%d", dateTime->tm_mday, dateTime->tm_mon,
							dateTime->tm_year,dateTime->tm_hour,dateTime->tm_min,dateTime->tm_sec);
			strftime(buffer,sizeof(buffer),"%y%m%d%H%M%S",dateTime);
			dataContainer->SetDataString(TAG_UPG_DateTimeLocalTrxn,buffer);

}
bool UPGTransaction::PrintMerchantCopy(transaction::GenericDataContainer *transactionDataParam)
{
	transaction::GenericDataContainer *transactionData = transactionDataParam;
	UPGTransactionReceipt receiptMerchantCopy("UPG_TRX_RCPT.html");
	receiptMerchantCopy.SetTransactionDataContainer(transactionData);
	receiptMerchantCopy.SetCustomerCopy(false);
	receiptMerchantCopy.execute();


	return true;
}

bool UPGTransaction::PrintCustomerCopy(transaction::GenericDataContainer *transactionDataParam)
{
	generic::AlertYesNoViewController vc;
		vc.setTitle("Confirm Print");
		vc.setHeader("Confirmation");
		vc.setMessage("Print a Customer Copy?");
		vc.setTimeout(5);
		vc.execute();

		if(vc.getReturnType() == VC_EVT_RET_YES || vc.getReturnType() == VC_EVT_RET_TIMEOUT)
		{
			transaction::GenericDataContainer *transactionData = transactionDataParam;
			UPGTransactionReceipt receiptMerchantCopy("UPG_TRX_RCPT.html");
			receiptMerchantCopy.SetTransactionDataContainer(transactionData);
			receiptMerchantCopy.SetCustomerCopy(true);
			receiptMerchantCopy.execute();
		}


	return true;
}

void UPGTransaction::showProgress(const std::string &header , const std::string &message ){

	std::string lTrxName;
	m_pTxnDC->GetDataString(TAG_TXN_TRN_NAME, lTrxName);

	generic::StatusVC::displayWaitingStatus(lTrxName,
			header,
			message);
}

void UPGTransaction::GenerateTransactionID(std::string &txnId){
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
bool UPGTransaction::askPrintCopy(std::string copy){
	generic::AlertYesNoViewController vc;
	vc.setTitle(copy+" Copy");
	vc.setHeader("Confirmation");
	vc.setMessage("Print "+copy+" Copy?");
	vc.setTimeout(5);
	vc.execute();
    bool res=false;
    if(vc.getReturnType() == VC_EVT_RET_YES || vc.getReturnType() == VC_EVT_RET_TIMEOUT)
	{
		res= true;
	}


	return res;
}
bool UPGTransaction::PrintISOLogs()
{
	std::string lisLogON="0";

	return true;
}
bool UPGTransaction::UpdateTxnInfo()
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
} /* namespace RefPayApp */
