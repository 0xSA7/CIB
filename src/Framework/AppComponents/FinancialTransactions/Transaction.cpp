/*
 * FinancialTransaction.cpp
 *
 *  Created on: Feb 18, 2015
 *      Author: gssdev
 */

#include "Transaction.h"
#include <log/liblog.h>
#include <html/prt.h>
#include <time.h>
#include <sstream>

#include "Framework\Core\Utilities\string_utils.h"//--HSHM--190418--
#include "Framework\AppComponents\Acquirer\AcquirerTags.h"
#include "Framework\Core\Shared\TransactionTags.h"
#include "Framework\AppComponents\Card\MerchantTags.h"
#include "Framework\Core\Card\CardTags.h"
#include "Framework\AppComponents\AppComponents.h"
#include "FinancialTransactionReceipt.h"
#include "Framework\AppComponents\Journal\VFIJournal.h"
#include "Framework\Presentation\Controllers\AlertMessageViewController.h"

namespace vfiafc {
Transaction::Transaction(const TransactionParams& params) {
	mParams = params;
	m_pTxnDC = new transaction::GenericDataContainer;
	ownsDataContainer=true;//--HSHM--071117--
	InitDataContainer();
}
Transaction::Transaction(const TransactionParams& params,transaction::GenericDataContainer * dataContainer){ //--HSHM--071117-- added
	mParams = params;
	ownsDataContainer=false;//--HSHM--071117--
	InitDataContainer(dataContainer);
	m_pTxnDC = dataContainer;
}

Transaction::~Transaction() {
	// TODO Auto-generated destructor stub
	//--HSHM--071117-- avoid delete if not owned by this class
	if(m_pTxnDC&&ownsDataContainer)
	{
		delete m_pTxnDC;
		m_pTxnDC = NULL;
	}
}
void Transaction::InitDataContainer(transaction::GenericDataContainer * dataContainer) {//--HSHM--071117-- added
	std::string txnId;
		GenerateTransactionID(txnId);
		// This transaction ID should be unique for every transaction, as journal is depend on this.
		dataContainer->SetDataString(TAG_TXN_ID, txnId);

		// Merchant stuff
		dataContainer->SetDataInt(TAG_MER_NUMBER, mParams.merchantId);
		dataContainer->SetDataString(TAG_MER_NAME, mParams.merchantName);
		dataContainer->SetDataString(TAG_MER_ADDRESS, mParams.merchantAddress);
		dataContainer->SetDataString(TAG_MER_CITY, mParams.merchantCity);
		dataContainer->SetDataString(TAG_ACQ_HOST_BUSINESS_DAY, mParams.businessDay);
		dataContainer->SetDataInt(TAG_ACQ_M_BATCH_NUMBER, mParams.batchNumber);
		dataContainer->SetDataInt(TAG_ACQ_M_STAN, mParams.txnNumber);//should separate the stan from receipt number
		dataContainer->SetDataString(TAG_TXN_RECEIPT_HEADER, mParams.txnReceiptHeader);
		dataContainer->SetDataString(TAG_TXN_RECEIPT_FOOTER, mParams.txnReceiptFooter);
		dataContainer->SetDataString(TAG_TXN_CURRENCY_NAME, mParams.currencyName);

		dataContainer->SetDataAmount(TAG_TXN_BASE_AMT, mParams.baseAmount);
		dataContainer->SetDataAmount(TAG_TXN_TIP_AMOUNT, mParams.tipAmount);
		dataContainer->SetDataAmount(TAG_TXN_CASHBACK_AMT, mParams.cashoutAmount);
		dataContainer->SetDataAmount(TAG_TXN_DISCOUNT_AMT, mParams.discountAmount);
		// mParams.totalAmount = mParams.baseAmount + mParams.tipAmount + mParams.cashoutAmount - mParams.discountAmount;
		dataContainer->SetDataAmount(TAG_TXN_TOTAL_AMT, mParams.totalAmount);

		// User
		dataContainer->SetDataInt(TAG_TXN_USER_ID, mParams.userId);

		// Card details
		dataContainer->SetDataChar(TAG_TXN_ACCOUNT_TYPE, mParams.accountType);
		//dataContainer->SetDataInt(TAG_CARD_CARD_TYPE, mParams.cardType);
		dataContainer->SetDataInt(TAG_CARD_ENTRY_MODE, mParams.cardEntryMode);
		dataContainer->SetDataString(TAG_CARD_PAN, mParams.cardPAN);
		dataContainer->SetDataString(TAG_CARD_EXPIRY_DATE, mParams.cardExpiryDate);
		dataContainer->SetDataString(TAG_CARD_CVV, mParams.cardCVV);
		dataContainer->SetDataInt(TAG_CARD_CVV_BYPASS_REASON, mParams.cvvBypassReason);
		dataContainer->SetDataInt(TAG_CARD_MANUAL_ENTRY_TYPE, mParams.manualEntryType);


	    dataContainer->SetDataString(TAG_CARD_TRACK2_DATA, mParams.track2Data);
	    dataContainer->SetDataInt(TAG_CARD_TRACK2_LENGTH, mParams.track2DataLen);

		std::string strTID = AppComponents::getInstance()->getNetworkProfile()->GetTerminalID();
		dataContainer->SetDataString(TAG_ACQ_M_TID, strTID);

		dataContainer->SetDataString(TAG_MER_ADDRESS, mParams.merchantAddress);
		dataContainer->SetDataString(TAG_MER_NAME, mParams.merchantName);
		dataContainer->SetDataString(TAG_MER_CITY, mParams.merchantCity);
		//set transaction start time
		time_t t = time(0);
		struct tm *dateTime = ::localtime(&t);
		dataContainer->SetDateTime(TAG_TXN_DATE_TIME, *dateTime);

}
void Transaction::InitDataContainer() {

	std::string txnId;
	GenerateTransactionID(txnId);
	// This transaction ID should be unique for every transaction, as journal is depend on this.
	m_pTxnDC->SetDataString(TAG_TXN_ID, txnId);
	
	// Merchant stuff
	m_pTxnDC->SetDataInt(TAG_MER_NUMBER, mParams.merchantId);
	m_pTxnDC->SetDataString(TAG_MER_NAME, mParams.merchantName);
	m_pTxnDC->SetDataString(TAG_MER_ADDRESS, mParams.merchantAddress);
	m_pTxnDC->SetDataString(TAG_MER_CITY, mParams.merchantCity);
	m_pTxnDC->SetDataString(TAG_ACQ_HOST_BUSINESS_DAY, mParams.businessDay);
	m_pTxnDC->SetDataInt(TAG_ACQ_M_BATCH_NUMBER, mParams.batchNumber);
	m_pTxnDC->SetDataString(TAG_TXN_RECEIPT_HEADER, mParams.txnReceiptHeader);
	m_pTxnDC->SetDataString(TAG_TXN_RECEIPT_FOOTER, mParams.txnReceiptFooter);
	m_pTxnDC->SetDataString(TAG_TXN_CURRENCY_NAME, mParams.currencyName);

	m_pTxnDC->SetDataAmount(TAG_TXN_BASE_AMT, mParams.baseAmount);
	m_pTxnDC->SetDataAmount(TAG_TXN_TIP_AMOUNT, mParams.tipAmount);
	m_pTxnDC->SetDataAmount(TAG_TXN_CASHBACK_AMT, mParams.cashoutAmount);
	m_pTxnDC->SetDataAmount(TAG_TXN_DISCOUNT_AMT, mParams.discountAmount);
	// mParams.totalAmount = mParams.baseAmount + mParams.tipAmount + mParams.cashoutAmount - mParams.discountAmount;
	m_pTxnDC->SetDataAmount(TAG_TXN_TOTAL_AMT, mParams.totalAmount);

	// User
	m_pTxnDC->SetDataInt(TAG_TXN_USER_ID, mParams.userId);

	// Card details
	m_pTxnDC->SetDataChar(TAG_TXN_ACCOUNT_TYPE, mParams.accountType);
	//m_pTxnDC->SetDataInt(TAG_CARD_CARD_TYPE, mParams.cardType);
	m_pTxnDC->SetDataInt(TAG_CARD_ENTRY_MODE, mParams.cardEntryMode);
	m_pTxnDC->SetDataString(TAG_CARD_PAN, mParams.cardPAN);
	m_pTxnDC->SetDataString(TAG_CARD_EXPIRY_DATE, mParams.cardExpiryDate);
	m_pTxnDC->SetDataString(TAG_CARD_CVV, mParams.cardCVV);
	m_pTxnDC->SetDataInt(TAG_CARD_CVV_BYPASS_REASON, mParams.cvvBypassReason);
	m_pTxnDC->SetDataInt(TAG_CARD_MANUAL_ENTRY_TYPE, mParams.manualEntryType);

	m_pTxnDC->SetDataString(TAG_CARD_TRACK2_DATA, mParams.track2Data);
	m_pTxnDC->SetDataInt(TAG_CARD_TRACK2_LENGTH, mParams.track2DataLen);


	std::string strTID = AppComponents::getInstance()->getNetworkProfile()->GetTerminalID();
	m_pTxnDC->SetDataString(TAG_ACQ_M_TID, strTID);

	//set transaction start time
	time_t t = time(0); 
	struct tm *dateTime = ::localtime(&t);		
	m_pTxnDC->SetDateTime(TAG_TXN_DATE_TIME, *dateTime);
}
bool Transaction::PrintDuplicate()
{
	if(m_pTxnDC)
		return PrintDuplicate(m_pTxnDC);
	return false;
}
bool Transaction::PrintDuplicate(transaction::GenericDataContainer *transactionDataParam)
{
	transaction::GenericDataContainer *transactionData = transactionDataParam;
	int isDCC = 0;
	transactionData->GetDataInt(TAG_TXN_IS_DCC,isDCC);
	std::string resFile ="TRX_RCPT.html";
	if(isDCC == 1){
		std::string symbol ="", decimal ="2";
		transactionData->GetDataString(TAG_TXN_DCC_DECIMAL,decimal);
		transactionData->GetDataString(TAG_TXN_DCC_CURR_SYMBOL,symbol);
		common::Amount dccBase,dccTotal;
		transactionData->GetDataAmount(TAG_TXN_BASE_DCC_AMT,dccBase);
		transactionData->GetDataAmount(TAG_TXN_TOTAL_DCC_AMT,dccTotal);
		dccBase.SetSymbol(symbol);
		dccBase.SetExponent(std::stoi(decimal));
		dccTotal.SetSymbol(symbol);
		dccTotal.SetExponent(std::stoi(decimal));

		transactionData->SetDataAmount(TAG_TXN_BASE_DCC_AMT,dccBase);
		transactionData->SetDataAmount(TAG_TXN_TOTAL_DCC_AMT,dccTotal);

		resFile = "TRX_RCPT_DCC.html";
	}
	FinancialTransactionReceipt receiptMerchantCopy(resFile);
	receiptMerchantCopy.SetTransactionDataContainer(transactionData);
	receiptMerchantCopy.SetCustomerCopy(false);
	receiptMerchantCopy.SetDuplicate(true);
	//receiptMerchantCopy.getCustomerPhone();
	receiptMerchantCopy.execute();
//	receiptMerchantCopy.PrintReceiptToPNG();
	return true;
}
void Transaction::PrintMerchantCopy()
{
	if(m_pTxnDC)
		PrintMerchantCopy(m_pTxnDC);
}

bool Transaction::PrintMerchantCopy(transaction::GenericDataContainer *transactionDataParam)
{

	transaction::GenericDataContainer *transactionData = transactionDataParam;
	int isDCC = 0;
	transactionData->GetDataInt(TAG_TXN_IS_DCC,isDCC);
	std::string resFile ="TRX_RCPT.html";
	if(isDCC == 1)
		resFile = "TRX_RCPT_DCC.html";
	FinancialTransactionReceipt receiptMerchantCopy(resFile);
	receiptMerchantCopy.SetTransactionDataContainer(transactionData);
	receiptMerchantCopy.SetCustomerCopy(false);
	receiptMerchantCopy.SetDuplicate(false);
	receiptMerchantCopy.execute();

	return true;
}
bool Transaction::PrintCustomerCopy()
{
	if(m_pTxnDC)
		return PrintCustomerCopy(m_pTxnDC);
	return false;
}

bool Transaction::PrintCustomerCopy(transaction::GenericDataContainer *transactionDataParam)
{
	transaction::GenericDataContainer *transactionData = transactionDataParam;

	int TrxStatus = -1;
	transactionData->GetDataInt(TAG_TXN_TRN_STATUS,TrxStatus);
	if(TrxStatus ==  common::APPROVED){
		int isDCC = 0;
		transactionData->GetDataInt(TAG_TXN_IS_DCC,isDCC);
		std::string resFile ="TRX_RCPT.html";
		if(isDCC == 1)
			resFile = "TRX_RCPT_DCC.html";
		FinancialTransactionReceipt receiptCustomerCopy(resFile);
		receiptCustomerCopy.SetTransactionDataContainer(transactionData);
		receiptCustomerCopy.SetCustomerCopy(true);
		receiptCustomerCopy.SetDuplicate(false);
		receiptCustomerCopy.execute();
	}

	return true;
}
void Transaction::GenerateTransactionID(std::string &txnId)
{
	time_t t = time(0);
	struct tm *dateTime = ::localtime(&t);
	assert(dateTime != NULL);

	// DDMMYYYYHHMMSS + random number
	std::ostringstream ss;
	ss << dateTime->tm_mday << dateTime->tm_mon << dateTime->tm_year
		<< dateTime->tm_hour << dateTime->tm_min << dateTime->tm_sec << rand();

	txnId = ss.str();
	DBGF_TRACE("TAG_TXN_SEQ_ID: %s", ss.str().c_str());
}


int Transaction::DeleteJrn()
{
	journal::IJournal* journal = AppComponents::getInstance()->getJournal();

	transaction::GenericDataContainer TxnDummy;
	

	int result = journal->Delete(0, TxnDummy);
	if(result != SUCCESS && result != VFI_JOURNAL_BATCH_EMPTY_ERROR)
		ERROR_RETURN(result);


	journal ->DeleteJournal();


	DBGF_TRACE("Journal Deleted OK");
	return SUCCESS;
}


int Transaction::GetTotals(common::Amount &purchases, common::Amount &refunds, common::Amount &TerminalTotals)
{
	journal::VFIJournal *journal = (journal::VFIJournal *)AppComponents::getInstance()->getJournal();

	journal::VFIBatchTotals BatchTotals;
	int result = journal->GetTotals(BatchTotals);

	if(result != SUCCESS && result != VFI_JOURNAL_BATCH_EMPTY_ERROR)
		ERROR_RETURN(result);

	purchases = BatchTotals.GetSaleAmount() + BatchTotals.GetTipAmount() + BatchTotals.GetCashBackAmount() - BatchTotals.GetVoidSaleAmount();
	refunds = BatchTotals.GetRefundAmount() - BatchTotals.GetVoidRefundAmount();
	TerminalTotals = BatchTotals.GetTerminalTotals();

	return SUCCESS;
}

bool Transaction::registerOffline(const std::string &strAuthCode) {

	IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();
	journal::IJournal* journal = AppComponents::getInstance()->getJournal();
	if(!acquirer || !journal)
		return false;


	string M_ID="";
	if(false == acquirer->GetMerchantID(M_ID))
	{
		DBGF_TRACE("Get M_ID failed");
		return false;
	}

	m_pTxnDC->SetDataString(TAG_ACQ_M_MID, M_ID);


	//--HSHM-- set batch number in TRX data container
	long batchNumber=0;
	if(false == acquirer->GetBatchNumber(batchNumber))
	{
		DBGF_TRACE("Get batchNumber failed");
		return false;
	}

	m_pTxnDC->SetDataLong(TAG_ACQ_M_BATCH_NUMBER, batchNumber);



	long stan = 0, txnInfo = 0;
	acquirer->GetStan(stan);
	acquirer->IncrementStan();

	m_pTxnDC->SetDataLong(TAG_ACQ_M_STAN,stan);
	m_pTxnDC->SetDataInt(TAG_TXN_TRN_STATUS, common::APPROVED);
	m_pTxnDC->GetDataLong(TAG_TXN_INFO, txnInfo);
	txnInfo |= (TXN_INFO_COMPLETED_OFFLINE | TXN_INFO_ADVICE /*| TXN_INFO_CVM_SIGNATURE */ |TXN_INFO_EFB_APPROVED);//ahmed
	m_pTxnDC->SetDataLong(TAG_TXN_INFO, txnInfo);

	//TODO: check if amount is under limit
	/*long FloorAmount = 0;
	common::Amount txnAmt;
	m_pTxnDC->GetDataLong(TAG_TXN_SALE_FLOORLIMIT, FloorAmount);
	m_pTxnDC->GetDataAmount(TAG_TXN_TOTAL_AMT, txnAmt);

	if((unsigned long long)txnAmt <= FloorAmount)
		m_pTxnDC->SetDataString(TAG_ACQ_M_AUTH_CODE, "000000");
	else*/
		m_pTxnDC->SetDataString(TAG_ACQ_M_AUTH_CODE, strAuthCode);

	/*long receiptInfo = 0L;
	m_pTxnDC->GetDataLong(TAG_TXN_RECEIPT_INFO, receiptInfo);
	receiptInfo |= (TXN_INFO_OFFLINE_INDICATOR | TXN_INFO_ACTIVATE_MERCHANT_RISK_BANNER);
	m_pTxnDC->SetDataLong(TAG_TXN_RECEIPT_INFO, receiptInfo);*/

	DBGF_TRACE("Transaction::ContinueOffline TDC updated, Saving...");
	DBGF_TRACE(" ");
//TODO uncomment the journal update after fixing its problem --HSHM--240817--


	int type = common::UNDEFINED;
	m_pTxnDC->GetDataInt(TAG_TXN_TRN_TYPE, type);


	if(journal->Update(*m_pTxnDC) != SUCCESS)
	{
		DBGF_TRACE("journal->Update failed");
		return false;
	}

	DBGF_TRACE("before receipt");
	acquirer->CommitAcquirerConfig();
	//showSuccessMessage("Approved");
	generic::AlertMessageViewController::displayNotification(mParams.name, "Approved");
	PrintMerchantCopy();

	PrintCustomerCopy();



	LOGF_TRACE("check if update Batch open time needed");
	std:string batchOpenTime;
	std::string currTime;
	AppComponents::getInstance()->getConfig()->get(config::CONFIG_ACQUIRER_BATCH_OPEN_TIME, batchOpenTime);

	long long ll_batchOpenTime=0L;

	if(  batchOpenTime.empty()||
		 (false==utility::strtoll(batchOpenTime.c_str(),ll_batchOpenTime,10)) ||
		 (ll_batchOpenTime==0L))
	{
		LOGF_TRACE("need to update Batch open time: %s",batchOpenTime.c_str());

		//utility::getCurrentDateTime(utility::YYYYMMDD,batchOpenTime);

		utility::getCurrentDateTime(utility::YYYYMMDD,batchOpenTime);
		utility::getCurrentDateTime(utility::HHMMSS, currTime);
		batchOpenTime=batchOpenTime+currTime;
		if (false==AppComponents::getInstance()->getConfig()->set(config::CONFIG_ACQUIRER_BATCH_OPEN_TIME, batchOpenTime))
		{
			LOGF_TRACE("Failed to set  Batch open time: %s",batchOpenTime.c_str());
		}
	}
	else
	{
		LOGF_TRACE("no need to update Batch open time: %s",batchOpenTime.c_str());

	}

	return true;
}

bool Transaction::RequiresSignature()
{
	if(!m_pTxnDC)
		return false;

	long transactionInfo = 0;
	m_pTxnDC->GetDataLong(TAG_TXN_INFO, transactionInfo);
	if(!(transactionInfo & TXN_INFO_CVM_SIGNATURE))
	{
		return false;
	}

	return true;
}

bool Transaction::AcceptSignature(bool bAccept)
{
	if(!m_pTxnDC)
		return false;

	journal::IJournal* journal = AppComponents::getInstance()->getJournal();
	if(!journal)
		return false;


	long transactionInfo = 0;
	m_pTxnDC->GetDataLong(TAG_TXN_INFO, transactionInfo);
	
	if(bAccept)
	{
		// Signature approved scenario
		transactionInfo |= TXN_INFO_SIGNATURE_ACCEPTED;
		m_pTxnDC->SetDataLong(TAG_TXN_INFO, transactionInfo);
		m_pTxnDC->SetDataInt(TAG_TXN_TRN_STATUS, common::APPROVED);
	}
	else
	{
		transactionInfo |= TXN_INFO_SIGNATURE_DECLINED;
		transactionInfo &= ~TXN_INFO_ADVICE;

		int HostDecision = 0;
		m_pTxnDC->GetDataInt(TAG_TXN_HOST_DECISION, HostDecision);

		if((HostDecision == HOST_APPROVED) || (HostDecision == PROCESS_SIGNATURE))
			transactionInfo |= TXN_INFO_REVERSAL;

		m_pTxnDC->SetDataLong(TAG_TXN_INFO, transactionInfo);
		m_pTxnDC->SetDataInt(TAG_TXN_TRN_STATUS, common::DECLINED);

	}

	if(journal->Update(*m_pTxnDC) != SUCCESS)
		return false;

	return true;
}

bool Transaction::UpdateTxnInfo()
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


} /* namespace vfiafc */
